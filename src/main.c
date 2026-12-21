#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <osmocom/core/bits.h>
#include <osmocom/codec/codec.h>
#include <osmocom/coding/gsm0503_coding.h>

#include "osmoextract.c"

int calc_ber_bytes(uint8_t* a, uint8_t* b, int n_bits_total, int start) {
    int n_errors = 0;

    for (int i = start; i < n_bits_total; i++) {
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

    int type = 0;
    if (argc > 3) {
        type = atoi(argv[3]);
    }

    int n_bytes = 0;
    int skip_bytes = 0;
    switch (type) {
        case 0:
            n_bytes = GSM_FR_BYTES;
            break;
        case 1:
            n_bytes = 40; // CS-3
            break;
        case 2:
            skip_bytes = 6;
            n_bytes = 61; // MCS-5
    }

    int r;
    int net_order = 0;

    uint8_t data_tx[n_bytes] = {};
    for (int i = skip_bytes; i < n_bytes; i++) {
        data_tx[i] = rand();
    }
    switch (type) {
        case 0:
            data_tx[0] = (0xd << 4);// | (data_tx[0] >> 4);
            break;
        case 2:
            data_tx[2] = 0b01000000;
            data_tx[3] = 0b00000001; // MCS-5/P2 (04.60)
            break;
    }

    ubit_t bursts[4*348] = {}; // Max possible (MCS-5)
    switch (type) {
        case 0:
            r = gsm0503_tch_fr_encode(bursts, data_tx, n_bytes, net_order);
            break;
        case 1:
            r = gsm0503_pdtch_encode(bursts, data_tx, n_bytes);
            break;
        case 2:
            r = gsm0503_pdtch_egprs_encode_ul(bursts, data_tx, n_bytes);
            break;
    }
    assert(r >= 0);

    sbit_t soft_bursts[sizeof bursts] = {};
    osmo_ubit2sbit(soft_bursts, bursts, sizeof bursts);

    // channel
    for (int i = 0; i < sizeof soft_bursts; i++) {
        // skip bits
        switch (type) {
            case 0:
            case 1:
                //continue;
                // steal bits
                if ((i % 116 == 57) || (i % 116 == 58))
                    continue;
                break;
            case 2:
                // header, q and some data bits
                switch (i % 348) {
                    case 144:
                    case 145:
                    case 147:
                    case 148:
                    case 150:
                    case 151:
                    case 195:
                    case 196:
                    case 198:
                    case 199:
                    case 201:
                    case 202:
                        continue;
                }
                if ((i % 348 >= 156) && (i % 348 <= 191))
                    continue;
                break;
            break;
        }

        double a = (double) rand() / RAND_MAX;
        if (a < p) {
            soft_bursts[i] *= -1;
        }
    }

    uint8_t data_rx[61] = {}; // max in all cases
    int n_bits_total = 0, n_errors_raw = 0, n_bits_total_f = 0;
    switch (type) {
        case 0:
            n_bits_total = n_bytes * 8;
            r = gsm0503_tch_fr_decode(data_rx, soft_bursts, net_order, 0, &n_errors_raw, &n_bits_total_f);
            break;
        case 1:
            n_bits_total = 315;
            r = gsm0503_pdtch_decode(data_rx, soft_bursts, NULL, &n_errors_raw, &n_bits_total_f);
            assert(r == n_bytes || r == -n_bytes);
            /*if (r != n_bytes) {
                r = -1;
            }*/
            break;
        case 2:
            n_bits_total = 487;
            r = gsm0503_pdtch_egprs_decode(data_rx, soft_bursts, 4*348, NULL, &n_errors_raw, &n_bits_total_f);
            assert(r == n_bytes || r == -14);
    }
    int block_err = r < 0;


    int skip_bits = 0;
    switch (type) {
        case 0:
            skip_bits = 8;
            break;
        case 1:
            skip_bits = 0;
            break;
        case 2:
            skip_bits = 38;
            break;
    }
    int n_errors_total = calc_ber_bytes(data_tx, data_rx, n_bits_total, skip_bits);

    int n_bits_c1, n_bits_c2, n_errors_c1, n_errors_c2;
    if (type == 0) {
        ubit_t w_tx[260], d_tx[260], w_rx[260], d_rx[260];

        tch_fr_disassemble(w_tx, data_tx, net_order);
        tch_fr_b_to_d(d_tx, w_tx);
        tch_fr_disassemble(w_rx, data_rx, net_order);
        tch_fr_b_to_d(d_rx, w_rx);

        n_bits_c1 = 182;
        n_bits_c2 = 78;
        n_errors_c1 = calc_ber_bits(d_tx, d_rx, n_bits_c1);
        n_errors_c2 = calc_ber_bits(&(d_tx[n_bits_c1]), &(d_rx[n_bits_c1]), n_bits_c2);
    }

    printf("block_err\t%d\n", block_err);
    printf("n_bits_total\t%d\n", n_bits_total);
    printf("n_errors_total\t%d\n", n_errors_total);
    printf("n_errors_raw\t%d\n", n_errors_raw);
    printf("n_bits_total_f\t%d\n", n_bits_total_f);

    if (type == 0) {
        printf("n_bits_c1\t%d\n", n_bits_c1);
        printf("n_bits_c2\t%d\n", n_bits_c2);
        printf("n_errors_c1\t%d\n", n_errors_c1);
        printf("n_errors_c2\t%d\n", n_errors_c2);
    }

    return 0;
}
