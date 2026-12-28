#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "syshead.h"

#ifdef USE_COMP

#include <inttypes.h>
#include <aioc/aioc.h>
#include "comp.h"
#include "error.h"
#include "status.h"

/* --- 1. PIhC (Header-Only Compression) --- */

static void
pihc_compress_init(struct compress_context *compctx)
{
    msg(D_INIT_MEDIUM, "PIhC header compression initializing (libAiOC)");
    PIhC_StatusReset(&compctx->state.pihc.tx);
    PIhC_StatusReset(&compctx->state.pihc.rx);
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
    (void)work;
    (void)frame;
    int orig_len = BLEN(buf);
    if (orig_len <= 0)
    {
        return;
    }

    int out_len = PIhC_Compress(&compctx->state.pihc.tx, BPTR(buf), orig_len,
                                compctx->out_buf, sizeof(compctx->out_buf));
    if (out_len <= 0 || out_len > (int)sizeof(compctx->out_buf))
    {
        msg(D_COMP_ERRORS, "PIhC compression error (%d)", out_len);
        buf->len = 0;
        return;
    }

    PIhC_StatusUpdate(&compctx->state.pihc.tx, (uint8_p)BPTR(buf), orig_len);

    buf->data = compctx->out_buf;
    buf->offset = 0;
    buf->len = out_len;
    buf->capacity = sizeof(compctx->out_buf);

    compctx->pre_compress += (counter_type)orig_len;
    compctx->post_compress += (counter_type)out_len;
}

static void
pihc_decompress(struct buffer *buf, struct buffer work,
                struct compress_context *compctx, const struct frame *frame)
{
    (void)work;
    (void)frame;
    int comp_len = BLEN(buf);
    if (comp_len <= 0)
    {
        return;
    }

    int orig_len = PIhC_Decompress(&compctx->state.pihc.rx, BPTR(buf), comp_len,
                                   compctx->out_buf, sizeof(compctx->out_buf));
    if (orig_len <= 0 || orig_len > (int)sizeof(compctx->out_buf))
    {
        msg(D_COMP_ERRORS, "PIhC decompression error (%d)", orig_len);
        buf->len = 0;
        return;
    }

    PIhC_StatusUpdate(&compctx->state.pihc.rx, compctx->out_buf, orig_len);

    buf->data = compctx->out_buf;
    buf->offset = 0;
    buf->len = orig_len;
    buf->capacity = sizeof(compctx->out_buf);

    compctx->pre_decompress += (counter_type)comp_len;
    compctx->post_decompress += (counter_type)orig_len;
}


/* --- 2. PIhC++ (Full 3-Stage AiOC: PIhC + UTFC + LIC) --- */

static void
pihcpp_compress_init(struct compress_context *compctx)
{
    msg(D_INIT_MEDIUM, "PIhC++ (AiOC 3-stage) compression initializing (libAiOC)");
    AiOC_StatusReset(&compctx->state.aioc.tx);
    AiOC_StatusReset(&compctx->state.aioc.rx);
}

static void
pihcpp_compress_uninit(struct compress_context *compctx)
{
    (void)compctx;
}

static void
pihcpp_compress(struct buffer *buf, struct buffer work,
                struct compress_context *compctx, const struct frame *frame)
{
    (void)work;
    (void)frame;
    int orig_len = BLEN(buf);
    if (orig_len <= 0)
    {
        return;
    }

    int out_len = AiOC_Compress(&compctx->state.aioc.tx, BPTR(buf), orig_len,
                                compctx->out_buf, sizeof(compctx->out_buf));
    if (out_len <= 0 || out_len > (int)sizeof(compctx->out_buf))
    {
        msg(D_COMP_ERRORS, "PIhC++ (AiOC) compression error (%d)", out_len);
        buf->len = 0;
        return;
    }

    AiOC_StatusUpdate(&compctx->state.aioc.tx, (uint8_p)BPTR(buf), orig_len);

    buf->data = compctx->out_buf;
    buf->offset = 0;
    buf->len = out_len;
    buf->capacity = sizeof(compctx->out_buf);

    compctx->pre_compress += (counter_type)orig_len;
    compctx->post_compress += (counter_type)out_len;
}

static void
pihcpp_decompress(struct buffer *buf, struct buffer work,
                  struct compress_context *compctx, const struct frame *frame)
{
    (void)work;
    (void)frame;
    int comp_len = BLEN(buf);
    if (comp_len <= 0)
    {
        return;
    }

    int orig_len = AiOC_Decompress_and_Status_Update(&compctx->state.aioc.rx,
                                                     BPTR(buf), comp_len,
                                                     compctx->out_buf, sizeof(compctx->out_buf));
    if (orig_len <= 0 || orig_len > (int)sizeof(compctx->out_buf))
    {
        msg(D_COMP_ERRORS, "PIhC++ (AiOC) decompression error (%d)", orig_len);
        buf->len = 0;
        return;
    }

    buf->data = compctx->out_buf;
    buf->offset = 0;
    buf->len = orig_len;
    buf->capacity = sizeof(compctx->out_buf);

    compctx->pre_decompress += (counter_type)comp_len;
    compctx->post_decompress += (counter_type)orig_len;
}


/* --- 3. Per-Stage Status Report Output --- */

void
pihc_print_status_stats(const struct compress_context *compctx, struct status_output *so)
{
    if (compctx->alg.compress == pihcpp_alg.compress)
    {
        const AiOC_status_t *tx = &compctx->state.aioc.tx;
        const AiOC_status_t *rx = &compctx->state.aioc.rx;

        status_printf(so, "AIOC TX PIhC saved bytes,%" PRId64, tx->PIhC_Performance);
        status_printf(so, "AIOC TX UTFC saved bytes,%" PRId64, tx->UtfC_Performance);
        status_printf(so, "AIOC TX LIC saved bytes,%" PRId64, tx->LIC_Performance);
        status_printf(so, "AIOC TX PIhC packets,%" PRId64, tx->Anzahl_PIhC_Compressed_Packets);
        status_printf(so, "AIOC TX UTFC packets,%" PRId64, tx->Anzahl_UtfC_Compressed_Packets);
        status_printf(so, "AIOC TX LIC packets,%" PRId64, tx->Anzahl_LIC_Compressed_Packets);
        status_printf(so, "AIOC TX bypassed packets,%" PRId64, tx->Anzahl_Bypass_Packets);

        status_printf(so, "AIOC RX PIhC saved bytes,%" PRId64, rx->PIhC_Performance);
        status_printf(so, "AIOC RX UTFC saved bytes,%" PRId64, rx->UtfC_Performance);
        status_printf(so, "AIOC RX LIC saved bytes,%" PRId64, rx->LIC_Performance);
        status_printf(so, "AIOC RX PIhC packets,%" PRId64, rx->Anzahl_PIhC_Compressed_Packets);
        status_printf(so, "AIOC RX UTFC packets,%" PRId64, rx->Anzahl_UtfC_Compressed_Packets);
        status_printf(so, "AIOC RX LIC packets,%" PRId64, rx->Anzahl_LIC_Compressed_Packets);
        status_printf(so, "AIOC RX bypassed packets,%" PRId64, rx->Anzahl_Bypass_Packets);
    }
}

const struct compress_alg pihc_alg = {
    "pihc",
    pihc_compress_init,
    pihc_compress_uninit,
    pihc_compress,
    pihc_decompress,
    pihc_print_status_stats
};

const struct compress_alg pihcpp_alg = {
    "pihc++",
    pihcpp_compress_init,
    pihcpp_compress_uninit,
    pihcpp_compress,
    pihcpp_decompress,
    pihc_print_status_stats
};



#endif /* USE_COMP */
