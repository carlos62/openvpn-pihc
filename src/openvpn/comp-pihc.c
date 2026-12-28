#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "syshead.h"

#ifdef USE_COMP

#include <inttypes.h>
#include "comp.h"
#include "error.h"
#include <aioc/aioc.h>

static void pihc_print_status_stats(const struct compress_context *compctx, struct status_output *so);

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
    (void)frame;
    int orig_len = BLEN(buf);
    if (orig_len <= 0)
    {
        return;
    }

    size_t cap = BCAP(&work);
    int out_len = PIhC_Compress(&compctx->state.pihc.tx, BPTR(buf), orig_len,
                                BPTR(&work), cap);
    if (out_len <= 0 || (size_t)out_len > cap)
    {
        msg(D_COMP_ERRORS, "PIhC compression error (%d, cap=%zu)", out_len, cap);
        buf->len = 0;
        return;
    }

    PIhC_StatusUpdate(&compctx->state.pihc.tx, (uint8_p)BPTR(buf), orig_len);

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

    size_t cap = BCAP(&work);
    int orig_len = PIhC_Decompress(&compctx->state.pihc.rx, BPTR(buf), comp_len,
                                   BPTR(&work), cap);
    if (orig_len <= 0 || (size_t)orig_len > cap)
    {
        msg(D_COMP_ERRORS, "PIhC decompression error (%d, cap=%zu)", orig_len, cap);
        buf->len = 0;
        return;
    }

    PIhC_StatusUpdate(&compctx->state.pihc.rx, (uint8_p)BPTR(&work), orig_len);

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
    pihc_decompress,
    pihc_print_status_stats
};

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
    (void)frame;
    int orig_len = BLEN(buf);
    if (orig_len <= 0)
    {
        return;
    }

    size_t cap = BCAP(&work);
    int out_len = AiOC_Compress(&compctx->state.aioc.tx, BPTR(buf), orig_len,
                                BPTR(&work), cap);
    if (out_len <= 0 || (size_t)out_len > cap)
    {
        msg(D_COMP_ERRORS, "PIhC++ (AiOC) compression error (%d, cap=%zu)", out_len, cap);
        buf->len = 0;
        return;
    }

    AiOC_StatusUpdate(&compctx->state.aioc.tx, (uint8_p)BPTR(buf), orig_len);

    work.len = out_len;
    compctx->pre_compress += (counter_type)orig_len;
    compctx->post_compress += (counter_type)out_len;
    *buf = work;
}

static void
pihcpp_decompress(struct buffer *buf, struct buffer work,
                  struct compress_context *compctx, const struct frame *frame)
{
    (void)frame;
    int comp_len = BLEN(buf);
    if (comp_len <= 0)
    {
        return;
    }

    size_t cap = BCAP(&work);
    int orig_len = AiOC_Decompress_and_Status_Update(&compctx->state.aioc.rx,
                                                     BPTR(buf), comp_len,
                                                     BPTR(&work), cap);
    if (orig_len <= 0 || (size_t)orig_len > cap)
    {
        msg(D_COMP_ERRORS, "PIhC++ (AiOC) decompression error (%d, cap=%zu)", orig_len, cap);
        buf->len = 0;
        return;
    }

    work.len = orig_len;
    compctx->pre_decompress += (counter_type)comp_len;
    compctx->post_decompress += (counter_type)orig_len;
    *buf = work;
}

const struct compress_alg pihcpp_alg = {
    "pihc++",
    pihcpp_compress_init,
    pihcpp_compress_uninit,
    pihcpp_compress,
    pihcpp_decompress,
    pihc_print_status_stats
};

/* --- 3. Status Report Output (OpenVPN STATISTICS) --- */

static void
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

#endif /* USE_COMP */
