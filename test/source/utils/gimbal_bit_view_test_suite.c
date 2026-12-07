#include "utils/gimbal_bit_view_test_suite.h"
#include <gimbal/test/gimbal_test_macros.h>
#include <gimbal/utils/gimbal_bit_view.h>
#include <gimbal/strings/gimbal_string_buffer.h>

#define GBL_SELF_TYPE GblBitViewTestSuite

GBL_TEST_FIXTURE {
    unsigned dummy;
};

/* GblBitView runs on big-endian CPUs too: every access is to a byte
 * (pBytes[bit >> 3], bit (bit & 7) of it), never to a wider word, so the
 * byte order of the CPU doesn't change which bit an index names. The
 * suite used to skip itself here on big endian ("Unimplemented for big
 * endian!"); it passes on the Saturn's SH-2, which is big endian
 * (saturn-fullset #503). */
GBL_TEST_INIT() {
    GBL_TEST_CASE_END;
}

GBL_TEST_FINAL() {
    GBL_TEST_CASE_END;
}

static GBL_RESULT verifyBits_(GblTestSuite* pSelf,
                              const GblBitView* pView,
                              const char* pPattern)
{
    GBL_CTX_BEGIN(pSelf);

    GBL_TEST_COMPARE(pView->length,
                     strlen(pPattern));

    for(size_t  b = 0; b < pView->length; ++b) {

        GBL_TEST_COMPARE(GblBitView_at(pView, b),
                         (pPattern[b] == '1')? GBL_TRUE : GBL_FALSE);
    }

    GBL_CTX_END();
}

GBL_TEST_CASE(fromBuffer) {
    char buffer[GBL_BIT_VIEW_BYTES(12)] = {
        0xfa, 0xbf
    };
    GblBitView view;

    GBL_TEST_COMPARE(GblBitView_fromBuffer(&view, buffer, 14, 1),
                     &view);

    GBL_TEST_CALL(verifyBits_(pSelf, &view, "10111111111110"));

    GBL_TEST_CASE_END;
}

GBL_TEST_CASE(fromView) {
    char buffer[GBL_BIT_VIEW_BYTES(12)] = {
        0xfa, 0xbf
    };

    const GblBitView view = {
        .pData = buffer,
        .length = 14,
        .offset = 1
    };

    GblBitView subView;

    GBL_TEST_COMPARE(GblBitView_fromView(&subView, &view, 5, 1),
                     &subView);

    GBL_TEST_CALL(verifyBits_(pSelf, &subView, "01111"));

    GBL_TEST_CASE_END;
}

GBL_TEST_CASE(string) {
    char buffer[GBL_BIT_VIEW_BYTES(12)] = {
        0xfa, 0xbf
    };

    const GblBitView view = {
        .pData = buffer,
        .length = 14,
        .offset = 1
    };

    GblStringBuffer strBuffer;

    GblStringBuffer_construct(&strBuffer);

    GBL_TEST_COMPARE(GblBitView_string(&view, &strBuffer, 1, 5),
                     "01111");

    GblStringBuffer_destruct(&strBuffer);

    GBL_TEST_CASE_END;
}

GBL_TEST_CASE(uint64) {
    char buffer[GBL_BIT_VIEW_BYTES(12)] = {
        0xfa, 0xbf
    };

    const GblBitView view = {
        .pData = buffer,
        .length = 14,
        .offset = 1
    };

    GblBitView subView;

    GBL_TEST_COMPARE(GblBitView_fromView(&subView, &view, 5, 1),
                     &subView);

    GBL_TEST_CALL(verifyBits_(pSelf, &subView, "01111"));


    GBL_TEST_COMPARE(GblBitView_uint64(&subView),
                     0x1e);

    GBL_TEST_CASE_END;
}

/* Bits 24 to 39 straddle the end of the buffer's first 32-bit word: a view
 * that read words would find them in byte 3 and byte 4 on a little-endian
 * CPU, but in byte 0 and byte 7 on a big-endian one. Read byte by byte,
 * they are 0xc5 then 0x3a, LSB first, on either. The buffer is aligned to
 * a word, so that such a word read would not stop on an address error
 * first (the SH-2 has no unaligned longword access). */
GBL_TEST_CASE(wordBoundary) {
    GBL_ALIGNAS(uint32_t) uint8_t buffer[8] = {
        0x00, 0x00, 0x00, 0xc5, 0x3a, 0x00, 0x00, 0x00
    };
    GblBitView view;

    GBL_TEST_COMPARE(GblBitView_fromBuffer(&view, buffer, 40, 0),
                     &view);

    GBL_TEST_CALL(verifyBits_(pSelf, &view, "000000000000000000000000"
                                            "1010001101011100"));

    GBL_TEST_COMPARE(GblBitView_uint64(&view, 24, 16),
                     0x3ac5);

    GBL_TEST_CASE_END;
}

GBL_TEST_REGISTER(fromBuffer,
                  fromView,
                  string,
                  uint64,
                  wordBoundary);
