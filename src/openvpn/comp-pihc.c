#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "syshead.h"

#ifdef USE_COMP

#include "comp.h"
#include "error.h"
#include "pihc.h"

static void
pihc_compress_init(struct compress_context *compctx)
{
    msg(D_INIT_MEDIUM, "PIhC compression initializing");
    StatusReset(&compctx->pihc_tx);
    StatusReset(&compctx->pihc_rx);
}

static void
pihc_compress_uninit(struct compress_context *compctx)
{
    (void)compctx;
}

static void
pihc_compress(struct buffer *buf, struct buffer work,
              struct compress_context *compctx, const struct frame *frame)
{
    (void)frame;
    int orig_len = BLEN(buf);
    if (orig_len <= 0)
    {
        return;
    }

    int out_len = PIC(&compctx->pihc_tx, BPTR(buf), orig_len,
                      BPTR(&work), BCAP(&work));
    if (out_len <= 0)
    {
        msg(D_COMP_ERRORS, "PIhC compression error (%d)", out_len);
        buf->len = 0;
        return;
    }

    StatusUpdate(&compctx->pihc_tx, (uint8_p)BPTR(buf), orig_len);

    work.len = out_len;
    compctx->pre_compress += (counter_type)orig_len;
    compctx->post_compress += (counter_type)out_len;
    *buf = work;
}

static void
pihc_decompress(struct buffer *buf, struct buffer work,
                struct compress_context *compctx, const struct frame *frame)
{
    (void)frame;
    int comp_len = BLEN(buf);
    if (comp_len <= 0)
    {
        return;
    }

    int orig_len = PID(&compctx->pihc_rx, BPTR(buf), comp_len,
                       BPTR(&work), BCAP(&work));
    if (orig_len <= 0)
    {
        msg(D_COMP_ERRORS, "PIhC decompression error (%d)", orig_len);
        buf->len = 0;
        return;
    }

    StatusUpdate(&compctx->pihc_rx, (uint8_p)BPTR(&work), orig_len);

    work.len = orig_len;
    compctx->pre_decompress += (counter_type)comp_len;
    compctx->post_decompress += (counter_type)orig_len;
    *buf = work;
}

const struct compress_alg pihc_alg = {
    "pihc",
    pihc_compress_init,
    pihc_compress_uninit,
    pihc_compress,
    pihc_decompress
};

#endif /* USE_COMP */
