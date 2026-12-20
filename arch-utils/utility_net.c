/******************************************************************************
- Filename:    utility_net.c
- Author:      <michkochris@gmail.com>
- Date:        2026-12-19
- Description: Layer 0 pure ANSI C89 multithreaded POSIX socket floor
               (non-blocking poll(), pthread worker pool, HTTP/1.1 FSM,
                redirect cross-origin scrubbing, and Tier 3 driver seam).
- LICENSE:     GPLv3
 ******************************************************************************/

#include "utility_net.h"

#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

struct utility_net_session {
    utility_tri_cfg_t cfg;
    utility_proto_t   preferred_proto;
};

static pthread_mutex_t g_driver_mu = PTHREAD_MUTEX_INITIALIZER;
static const utility_net_driver_t *g_custom_driver = NULL;

/* Forward declarations for built-in POSIX driver */
static utility_error_t posix_driver_execute(
    utility_net_session_t *session,
    const utility_net_req_t *req,
    utility_net_resp_t *resp
);
static utility_error_t posix_driver_execute_batch(
    utility_net_session_t *session,
    const utility_net_req_t *reqs,
    utility_net_resp_t *resps,
    size_t count
);

static const utility_net_driver_t g_posix_driver = {
    "arch-utils-posix-pthread-http1.1",
    0, /* supports_tls */
    0, /* supports_http2 */
    0, /* supports_http3 */
    posix_driver_execute,
    posix_driver_execute_batch
};

utility_net_session_t *utility_net_session_create(
    const utility_tri_cfg_t *cfg,
    utility_proto_t preferred_proto
) {
    utility_net_session_t *s;

    s = (utility_net_session_t *)calloc(1, sizeof(*s));
    if (!s) {
        return NULL;
    }
    if (cfg) {
        s->cfg = *cfg;
    } else {
        utility_tri_cfg_init(&s->cfg);
    }
    if (s->cfg.max_threads < UTILITY_CFG_MIN_THREADS) {
        s->cfg.max_threads = UTILITY_CFG_MIN_THREADS;
    }
    if (s->cfg.max_threads > UTILITY_CFG_MAX_THREADS) {
        s->cfg.max_threads = UTILITY_CFG_MAX_THREADS;
    }
    s->preferred_proto = preferred_proto;
    return s;
}

void utility_net_session_destroy(utility_net_session_t *session) {
    if (!session) {
        return;
    }
    free(session);
}

const utility_tri_cfg_t *utility_net_session_config(const utility_net_session_t *session) {
    return session ? &session->cfg : NULL;
}

utility_proto_t utility_net_session_proto(const utility_net_session_t *session) {
    return session ? session->preferred_proto : UTILITY_PROTO_AUTO;
}

void utility_net_register_driver(const utility_net_driver_t *driver) {
    pthread_mutex_lock(&g_driver_mu);
    g_custom_driver = driver;
    pthread_mutex_unlock(&g_driver_mu);
}

const utility_net_driver_t *utility_net_active_driver(void) {
    const utility_net_driver_t *drv;
    pthread_mutex_lock(&g_driver_mu);
    drv = g_custom_driver ? g_custom_driver : &g_posix_driver;
    pthread_mutex_unlock(&g_driver_mu);
    return drv;
}

/* --- Non-blocking POSIX TCP Helpers --- */

static int net_set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static int net_poll_fd(int fd, short events, int timeout_ms) {
    struct pollfd pfd;
    int rc;

    pfd.fd = fd;
    pfd.events = events;
    pfd.revents = 0;

    do {
        rc = poll(&pfd, 1, timeout_ms);
    } while (rc < 0 && errno == EINTR);

    if (rc <= 0) {
        return -1;
    }
    if (pfd.revents & (POLLERR | POLLNVAL)) {
        return -1;
    }
    return 0;
}

static int net_connect_tcp(const char *host, uint16_t port, int connect_timeout_ms) {
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    struct addrinfo *rp;
    char port_str[16];
    int sock = -1;
    int gai_rc;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    sprintf(port_str, "%u", (unsigned int)port);
    gai_rc = getaddrinfo(host, port_str, &hints, &res);
    if (gai_rc != 0 || !res) {
        return -1;
    }

    for (rp = res; rp != NULL; rp = rp->ai_next) {
        int fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        int rc;
        if (fd < 0) {
            continue;
        }
        if (net_set_nonblocking(fd) != 0) {
            close(fd);
            continue;
        }
        rc = connect(fd, rp->ai_addr, rp->ai_addrlen);
        if (rc == 0) {
            sock = fd;
            break;
        }
        if (errno == EINPROGRESS) {
            int so_err = 0;
            socklen_t so_len = (socklen_t)sizeof(so_err);
            if (net_poll_fd(fd, POLLOUT, connect_timeout_ms) == 0 &&
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_err, &so_len) == 0 &&
                so_err == 0) {
                sock = fd;
                break;
            }
        }
        close(fd);
    }

    freeaddrinfo(res);
    return sock;
}

static utility_error_t net_send_all(int fd, const char *buf, size_t len, int io_timeout_ms) {
    size_t sent = 0;

    while (sent < len) {
        ssize_t n = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);
        if (n > 0) {
            sent += (size_t)n;
            continue;
        }
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (net_poll_fd(fd, POLLOUT, io_timeout_ms) != 0) {
                return UTILITY_ERR_NET;
            }
            continue;
        }
        return UTILITY_ERR_NET;
    }
    return UTILITY_SUCCESS;
}

/* Progress-observing pass-through sink used inside posix_driver_execute */
typedef struct {
    utility_sink_fn      downstream;
    void                *downstream_ctx;
    utility_progress_fn  progress_cb;
    void                *progress_ctx;
    const utility_http_fsm_t *fsm;
    uint64_t             done;
} net_progress_sink_t;

static long net_progress_sink_write(const void *buf, size_t len, void *ctx) {
    net_progress_sink_t *ps = (net_progress_sink_t *)ctx;
    long rc = 0;

    if (buf == NULL && len == 0) {
        if (ps->downstream) {
            rc = ps->downstream(NULL, 0, ps->downstream_ctx);
            if (rc < 0) {
                return rc;
            }
        }
        if (ps->progress_cb) {
            uint64_t tot = (ps->fsm && ps->fsm->has_content_length) ? ps->fsm->content_length : ps->done;
            ps->progress_cb(ps->done, tot, ps->progress_ctx);
        }
        return (long)UTILITY_SUCCESS;
    }

    if (ps->downstream) {
        rc = ps->downstream(buf, len, ps->downstream_ctx);
        if (rc < 0) {
            return rc;
        }
    }
    ps->done += (uint64_t)len;
    if (ps->progress_cb) {
        uint64_t tot = (ps->fsm && ps->fsm->has_content_length) ? ps->fsm->content_length : 0;
        ps->progress_cb(ps->done, tot, ps->progress_ctx);
    }
    return (long)len;
}

static utility_error_t posix_driver_execute(
    utility_net_session_t *session,
    const utility_net_req_t *req,
    utility_net_resp_t *resp
) {
    utility_http_url_t cur_url;
    utility_http_header_t filtered_hdrs[64];
    size_t filtered_cnt = 0;
    const char *method;
    int max_redir;
    int conn_to;
    int io_to;
    int redir_count = 0;
    int stripped_sensitive = 0;
    utility_error_t rc;
    size_t i;

    if (!session || !req || !req->url) {
        return UTILITY_ERROR_NULL_POINTER;
    }
    if (resp) {
        memset(resp, 0, sizeof(*resp));
        resp->negotiated_proto = UTILITY_PROTO_HTTP1_1;
        resp->error = UTILITY_SUCCESS;
    }

    /* Built-in POSIX driver strictly speaks HTTP/1.1 */
    if (session->preferred_proto == UTILITY_PROTO_HTTP2 ||
        session->preferred_proto == UTILITY_PROTO_HTTP3) {
        if (resp) resp->error = UTILITY_ERR_NOT_IMPLEMENTED;
        return UTILITY_ERR_NOT_IMPLEMENTED;
    }

    rc = utility_http_parse_url(req->url, &cur_url);
    if (rc != UTILITY_SUCCESS) {
        if (resp) resp->error = rc;
        return rc;
    }

    method = (req->method && req->method[0] != '\0') ? req->method : "GET";
    max_redir = (req->max_redirects > 0) ? req->max_redirects : UTILITY_NET_DEFAULT_MAX_REDIRECTS;
    conn_to = (req->connect_timeout_ms > 0) ? req->connect_timeout_ms : session->cfg.connect_timeout_ms;
    io_to = (req->io_timeout_ms > 0) ? req->io_timeout_ms : session->cfg.io_timeout_ms;
    if (conn_to <= 0) conn_to = 15000;
    if (io_to <= 0) io_to = 30000;

    for (;;) {
        char req_buf[8192];
        size_t req_len = 0;
        unsigned char io_buf[UTILITY_NET_IO_BUF_SZ];
        utility_http_fsm_t fsm;
        net_progress_sink_t psink;
        int sock;
        int is_head = utility_http_ascii_ieq(method, "HEAD");

        /* Never silently downgrade https:// to plaintext HTTP */
        if (cur_url.is_https) {
            if (resp) resp->error = UTILITY_ERR_NOT_IMPLEMENTED;
            return UTILITY_ERR_NOT_IMPLEMENTED;
        }

        filtered_cnt = 0;
        if (req->headers && req->header_count > 0) {
            for (i = 0; i < req->header_count && filtered_cnt < 64; i++) {
                if (stripped_sensitive && utility_http_is_sensitive_header(req->headers[i].name)) {
                    continue;
                }
                filtered_hdrs[filtered_cnt++] = req->headers[i];
            }
        }

        rc = utility_http_format_request(
            req_buf, sizeof(req_buf), &req_len,
            method, &cur_url,
            filtered_cnt > 0 ? filtered_hdrs : NULL, filtered_cnt,
            req->range_start,
            0 /* close after response in single-shot POSIX worker */
        );
        if (rc != UTILITY_SUCCESS) {
            if (resp) resp->error = rc;
            return rc;
        }

        sock = net_connect_tcp(cur_url.host, cur_url.port, conn_to);
        if (sock < 0) {
            if (resp) resp->error = UTILITY_ERR_NET;
            return UTILITY_ERR_NET;
        }

        rc = net_send_all(sock, req_buf, req_len, io_to);
        if (rc != UTILITY_SUCCESS) {
            close(sock);
            if (resp) resp->error = rc;
            return rc;
        }

        /* Defer body sink delivery until we know this isn't a redirect */
        memset(&psink, 0, sizeof(psink));
        psink.downstream = req->body_sink;
        psink.downstream_ctx = req->body_sink_ctx;
        psink.progress_cb = req->progress_cb;
        psink.progress_ctx = req->progress_ctx;
        psink.fsm = &fsm;

        utility_http_fsm_init(
            &fsm,
            is_head,
            (req->body_sink || req->progress_cb) ? net_progress_sink_write : NULL,
            &psink,
            req->header_cb,
            req->header_cb_ctx
        );

        rc = UTILITY_SUCCESS;
        while (!utility_http_fsm_is_done(&fsm) && !utility_http_fsm_is_error(&fsm)) {
            ssize_t n;
            size_t consumed = 0;

            if (net_poll_fd(sock, POLLIN, io_to) != 0) {
                rc = UTILITY_ERR_NET;
                break;
            }
            n = recv(sock, io_buf, sizeof(io_buf), 0);
            if (n < 0) {
                if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
                    continue;
                }
                rc = UTILITY_ERR_NET;
                break;
            }
            if (n == 0) {
                rc = utility_http_fsm_eof(&fsm);
                break;
            }

            /* Suppress body sink on redirect responses so caller sink only sees final target */
            if (utility_sm_state(&fsm.sm) != UTILITY_HTTP_ST_STATUS_LINE &&
                utility_http_fsm_is_redirect(&fsm)) {
                fsm.body_sink = NULL;
            }

            rc = utility_http_fsm_feed(&fsm, io_buf, (size_t)n, &consumed);
            if (rc != UTILITY_SUCCESS) {
                break;
            }
        }

        close(sock);

        if (rc != UTILITY_SUCCESS) {
            if (resp) {
                resp->status_code = fsm.status_code;
                resp->error = rc;
            }
            return rc;
        }

        if (utility_http_fsm_is_redirect(&fsm)) {
            utility_http_url_t next_url;
            int cross_origin = 0;

            if (redir_count >= max_redir) {
                if (resp) {
                    resp->status_code = fsm.status_code;
                    resp->redirects_followed = redir_count;
                    resp->error = UTILITY_ERR_PROTOCOL;
                }
                return UTILITY_ERR_PROTOCOL;
            }
            rc = utility_http_resolve_redirect(&cur_url, fsm.location, &next_url, &cross_origin);
            if (rc != UTILITY_SUCCESS) {
                if (resp) resp->error = rc;
                return rc;
            }
            if (cross_origin) {
                stripped_sensitive = 1;
            }
            if (fsm.status_code == 303 && !utility_http_ascii_ieq(method, "HEAD")) {
                method = "GET";
            }
            cur_url = next_url;
            redir_count++;
            continue;
        }

        if (resp) {
            resp->status_code = fsm.status_code;
            resp->negotiated_proto = UTILITY_PROTO_HTTP1_1;
            resp->content_length = fsm.has_content_length ? fsm.content_length : fsm.body_bytes_received;
            resp->bytes_received = fsm.body_bytes_received;
            resp->redirects_followed = redir_count;
            resp->error = UTILITY_SUCCESS;
        }
        return UTILITY_SUCCESS;
    }
}

/* --- POSIX pthread Worker Pool for Batch Execution --- */

typedef struct {
    utility_net_session_t    *session;
    const utility_net_req_t  *reqs;
    utility_net_resp_t       *resps;
    size_t                    count;
    size_t                    next_idx;
    pthread_mutex_t           mu;
} net_batch_pool_t;

static void *net_batch_worker(void *arg) {
    net_batch_pool_t *pool = (net_batch_pool_t *)arg;

    for (;;) {
        size_t idx;
        utility_net_resp_t local_resp;
        utility_error_t rc;

        pthread_mutex_lock(&pool->mu);
        if (pool->next_idx >= pool->count) {
            pthread_mutex_unlock(&pool->mu);
            break;
        }
        idx = pool->next_idx++;
        pthread_mutex_unlock(&pool->mu);

        rc = posix_driver_execute(pool->session, &pool->reqs[idx], &local_resp);
        if (pool->resps) {
            pool->resps[idx] = local_resp;
            pool->resps[idx].error = rc;
        }
    }
    return NULL;
}

static utility_error_t posix_driver_execute_batch(
    utility_net_session_t *session,
    const utility_net_req_t *reqs,
    utility_net_resp_t *resps,
    size_t count
) {
    int nthreads;
    size_t i;
    utility_error_t first_err = UTILITY_SUCCESS;

    if (!session || !reqs) {
        return UTILITY_ERROR_NULL_POINTER;
    }
    if (count == 0) {
        return UTILITY_SUCCESS;
    }

    nthreads = session->cfg.max_threads;
    if (nthreads < 1) nthreads = 1;
    if (nthreads > UTILITY_CFG_MAX_THREADS) nthreads = UTILITY_CFG_MAX_THREADS;
    if ((size_t)nthreads > count) nthreads = (int)count;

    if (nthreads == 1) {
        for (i = 0; i < count; i++) {
            utility_net_resp_t tmp;
            utility_error_t rc = posix_driver_execute(session, &reqs[i], &tmp);
            if (resps) {
                resps[i] = tmp;
                resps[i].error = rc;
            }
            if (rc != UTILITY_SUCCESS && first_err == UTILITY_SUCCESS) {
                first_err = rc;
            }
        }
        return first_err;
    }

    {
        net_batch_pool_t pool;
        pthread_t tids[UTILITY_CFG_MAX_THREADS];
        int spawned = 0;
        int t;

        memset(&pool, 0, sizeof(pool));
        pool.session = session;
        pool.reqs = reqs;
        pool.resps = resps;
        pool.count = count;
        pool.next_idx = 0;
        pthread_mutex_init(&pool.mu, NULL);

        for (t = 0; t < nthreads; t++) {
            if (pthread_create(&tids[t], NULL, net_batch_worker, &pool) == 0) {
                spawned++;
            } else {
                break;
            }
        }
        if (spawned == 0) {
            net_batch_worker(&pool);
        } else {
            for (t = 0; t < spawned; t++) {
                pthread_join(tids[t], NULL);
            }
        }
        pthread_mutex_destroy(&pool.mu);

        if (resps) {
            for (i = 0; i < count; i++) {
                if (resps[i].error != UTILITY_SUCCESS && first_err == UTILITY_SUCCESS) {
                    first_err = resps[i].error;
                }
            }
        }
    }
    return first_err;
}

utility_error_t utility_net_execute(
    utility_net_session_t *session,
    const utility_net_req_t *req,
    utility_net_resp_t *resp
) {
    const utility_net_driver_t *drv = utility_net_active_driver();
    if (!drv || !drv->execute) {
        return UTILITY_ERR_NOT_IMPLEMENTED;
    }
    return drv->execute(session, req, resp);
}

utility_error_t utility_net_execute_batch(
    utility_net_session_t *session,
    const utility_net_req_t *reqs,
    utility_net_resp_t *resps,
    size_t count
) {
    const utility_net_driver_t *drv = utility_net_active_driver();
    if (!drv) {
        return UTILITY_ERR_NOT_IMPLEMENTED;
    }
    if (drv->execute_batch) {
        return drv->execute_batch(session, reqs, resps, count);
    }
    /* Fallback to sequential dispatch if custom driver only supplies execute() */
    {
        size_t i;
        utility_error_t first_err = UTILITY_SUCCESS;
        for (i = 0; i < count; i++) {
            utility_net_resp_t tmp;
            utility_error_t rc = drv->execute(session, &reqs[i], &tmp);
            if (resps) {
                resps[i] = tmp;
                resps[i].error = rc;
            }
            if (rc != UTILITY_SUCCESS && first_err == UTILITY_SUCCESS) {
                first_err = rc;
            }
        }
        return first_err;
    }
}

/* --- Distro-Blind Multithreaded Package/Repo File Downloader --- */

typedef struct {
    utility_net_session_t *session;
    utility_dl_job_t      *jobs;
    size_t                 count;
    size_t                 next_idx;
    utility_progress_fn    progress_cb;
    void                  *progress_ctx;
    uint64_t               total_done;
    uint64_t               total_expected;
    pthread_mutex_t        mu;
} repo_dl_pool_t;

typedef struct {
    repo_dl_pool_t *pool;
    uint64_t        last_reported;
} repo_dl_prog_ctx_t;

static void repo_dl_job_progress(uint64_t done, uint64_t total, void *ctx) {
    repo_dl_prog_ctx_t *pctx = (repo_dl_prog_ctx_t *)ctx;
    uint64_t delta;
    uint64_t agg_done;
    uint64_t agg_total;

    (void)total;
    if (!pctx || !pctx->pool || !pctx->pool->progress_cb) {
        return;
    }
    if (done <= pctx->last_reported) {
        return;
    }
    delta = done - pctx->last_reported;
    pctx->last_reported = done;

    pthread_mutex_lock(&pctx->pool->mu);
    pctx->pool->total_done += delta;
    agg_done = pctx->pool->total_done;
    agg_total = pctx->pool->total_expected;
    pthread_mutex_unlock(&pctx->pool->mu);

    pctx->pool->progress_cb(agg_done, agg_total, pctx->pool->progress_ctx);
}

static utility_error_t repo_download_one(repo_dl_pool_t *pool, utility_dl_job_t *job) {
    char part_path[UTILITY_CFG_PATH_MAX + 8];
    int fd;
    utility_fd_sink_t fdsink;
    utility_sha256_sink_t shasink;
    utility_net_req_t req;
    utility_net_resp_t resp;
    repo_dl_prog_ctx_t pctx;
    utility_error_t rc;
    size_t dlen;

    if (!job || !job->url || !job->dest_path) {
        return UTILITY_ERROR_NULL_POINTER;
    }
    dlen = strlen(job->dest_path);
    if (dlen + 6 >= sizeof(part_path)) {
        job->result = UTILITY_ERROR_BUFFER_OVERFLOW;
        return job->result;
    }
    memcpy(part_path, job->dest_path, dlen);
    memcpy(part_path + dlen, ".part", 6);

    fd = open(part_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        job->result = UTILITY_ERROR;
        return job->result;
    }

    utility_fd_sink_init(&fdsink, fd, 0);
    utility_sha256_sink_init(&shasink, utility_fd_sink_write, &fdsink, job->expected_sha256);

    memset(&req, 0, sizeof(req));
    req.method = "GET";
    req.url = job->url;
    req.body_sink = utility_sha256_sink_write;
    req.body_sink_ctx = &shasink;

    pctx.pool = pool;
    pctx.last_reported = 0;
    if (pool->progress_cb) {
        req.progress_cb = repo_dl_job_progress;
        req.progress_ctx = &pctx;
    }

    rc = utility_net_execute(pool->session, &req, &resp);
    close(fd);

    job->http_status = resp.status_code;
    job->bytes_written = fdsink.bytes_written;
    if (shasink.finalized) {
        memcpy(job->actual_sha256, shasink.hex, 65);
    }

    if (rc != UTILITY_SUCCESS) {
        unlink(part_path);
        job->result = rc;
        return rc;
    }
    if (resp.status_code != 200 && resp.status_code != 206) {
        unlink(part_path);
        job->result = UTILITY_ERR_NET;
        return UTILITY_ERR_NET;
    }
    if (rename(part_path, job->dest_path) != 0) {
        unlink(part_path);
        job->result = UTILITY_ERROR;
        return UTILITY_ERROR;
    }

    job->result = UTILITY_SUCCESS;
    return UTILITY_SUCCESS;
}

static void *repo_dl_worker(void *arg) {
    repo_dl_pool_t *pool = (repo_dl_pool_t *)arg;

    for (;;) {
        size_t idx;
        pthread_mutex_lock(&pool->mu);
        if (pool->next_idx >= pool->count) {
            pthread_mutex_unlock(&pool->mu);
            break;
        }
        idx = pool->next_idx++;
        pthread_mutex_unlock(&pool->mu);

        repo_download_one(pool, &pool->jobs[idx]);
    }
    return NULL;
}

utility_error_t utility_repo_download_multiple(
    const utility_tri_cfg_t *cfg,
    utility_dl_job_t *jobs,
    size_t job_count,
    utility_progress_fn progress_cb,
    void *progress_ctx
) {
    utility_net_session_t *session;
    repo_dl_pool_t pool;
    size_t i;
    int nthreads;
    utility_error_t first_err = UTILITY_SUCCESS;

    if (!jobs && job_count > 0) {
        return UTILITY_ERROR_NULL_POINTER;
    }
    if (job_count == 0) {
        return UTILITY_SUCCESS;
    }

    session = utility_net_session_create(cfg, UTILITY_PROTO_AUTO);
    if (!session) {
        return UTILITY_ERROR_MEMORY_ALLOCATION;
    }

    memset(&pool, 0, sizeof(pool));
    pool.session = session;
    pool.jobs = jobs;
    pool.count = job_count;
    pool.next_idx = 0;
    pool.progress_cb = progress_cb;
    pool.progress_ctx = progress_ctx;
    for (i = 0; i < job_count; i++) {
        pool.total_expected += jobs[i].expected_size;
        jobs[i].result = UTILITY_ERROR;
        jobs[i].actual_sha256[0] = '\0';
    }
    pthread_mutex_init(&pool.mu, NULL);

    nthreads = session->cfg.max_threads;
    if (nthreads < 1) nthreads = 1;
    if (nthreads > UTILITY_CFG_MAX_THREADS) nthreads = UTILITY_CFG_MAX_THREADS;
    if ((size_t)nthreads > job_count) nthreads = (int)job_count;

    if (nthreads == 1) {
        repo_dl_worker(&pool);
    } else {
        pthread_t tids[UTILITY_CFG_MAX_THREADS];
        int spawned = 0;
        int t;
        for (t = 0; t < nthreads; t++) {
            if (pthread_create(&tids[t], NULL, repo_dl_worker, &pool) == 0) {
                spawned++;
            } else {
                break;
            }
        }
        if (spawned == 0) {
            repo_dl_worker(&pool);
        } else {
            for (t = 0; t < spawned; t++) {
                pthread_join(tids[t], NULL);
            }
        }
    }

    pthread_mutex_destroy(&pool.mu);
    utility_net_session_destroy(session);

    for (i = 0; i < job_count; i++) {
        if (jobs[i].result != UTILITY_SUCCESS && first_err == UTILITY_SUCCESS) {
            first_err = jobs[i].result;
        }
    }
    return first_err;
}
