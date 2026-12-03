#include <stdio.h>
#include <assert.h>
#include <osmocom/core/bits.h>
#include <osmocom/codec/codec.h>
#include <osmocom/coding/gsm0503_coding.h>

#include "osmoextract.c"

int calc_ber_bytes(uint8_t* a, uint8_t* b, int n_bits_total) {
    int n_errors = 0;

    for (int i = 0; i < n_bits_total; i++) {
        ubit_t x = a[i >> 3];
        ubit_t y = b[i >> 3];

        if (((x >> i%8) & 1) != ((y >> i%8) & 1)) {
            n_errors += 1;
        }
    }

    return n_errors;
}

int calc_ber_bits(ubit_t* a, ubit_t* b, int n_bits_total) {
    int n_errors = 0;

    for (int i = 0; i < n_bits_total; i++) {
        n_errors += a[i] != b[i];
    }

    return n_errors;
}

int main(int argc, char** argv) {
    double p = 0.002; // bit flipping probability
    if (argc > 1) {
        p = atof(argv[1]);
    }

    srand(42);
    if (argc > 2) {
        srand(atoi(argv[2]));
    }

    int r;
    int net_order = 0;

    uint8_t data_tx[GSM_FR_BYTES] = {};
    data_tx[0] = 0xd << 4;
    ubit_t bursts[8*116] = {};

    r = gsm0503_tch_fr_encode(bursts, data_tx, GSM_FR_BYTES, net_order);
    assert(!r);

    sbit_t soft_bursts[sizeof bursts] = {};
    osmo_ubit2sbit(soft_bursts, bursts, sizeof bursts);

    // channel
    for (int i = 0; i < sizeof soft_bursts; i++) {
        double a = (double) rand() / RAND_MAX;
        if (a < p) {
            soft_bursts[i] *= -1;
        }
    }

    uint8_t data_rx[GSM_FR_BYTES] = {};
    r = gsm0503_tch_fr_decode(data_rx, soft_bursts, net_order, 0, NULL, NULL);
    int block_err = r < 0;

    int n_bits_total = GSM_FR_BYTES*8;
    int n_errors_total = calc_ber_bytes(data_tx, data_rx, n_bits_total);

    ubit_t w_tx[260], d_tx[260], w_rx[260], d_rx[260];

    tch_fr_disassemble(w_tx, data_tx, net_order);
    tch_fr_b_to_d(d_tx, w_tx);
    tch_fr_disassemble(w_rx, data_rx, net_order);
    tch_fr_b_to_d(d_rx, w_rx);

    int n_bits_c1 = 182;
    int n_bits_c2 = 78;
    int n_errors_c1 = calc_ber_bits(d_tx, d_rx, n_bits_c1);
    int n_errors_c2 = calc_ber_bits(&(d_tx[n_bits_c1]), &(d_rx[n_bits_c1]), n_bits_c2);

    printf("n_bits_total\t%d\n", n_bits_total);
    printf("n_errors_total\t%d\n", n_errors_total);
    printf("n_bits_c1\t%d\n", n_bits_c1);
    printf("n_bits_c2\t%d\n", n_bits_c2);
    printf("n_errors_c1\t%d\n", n_errors_c1);
    printf("n_errors_c2\t%d\n", n_errors_c2);
    printf("block_err\t%d\n", block_err);

    return 0;
}
