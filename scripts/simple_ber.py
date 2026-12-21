import numpy as np
import matplotlib.pyplot as plt
import random
import subprocess
from tqdm import tqdm

OUT = './build/plot.png'

BIN = './build/main'
NITER = 2000
p = np.linspace(0, .1, 20)
tpp = [0, 1, 2]
ber = np.zeros((len(tpp), len(p)))
ber_raw = np.zeros((len(tpp), len(p)))
block_err = np.zeros((len(tpp), len(p)))
ber_c1 = np.zeros(p.shape)
ber_c2 = np.zeros(p.shape)

random.seed(42)

for tp in tpp:
    for i, pp in tqdm(list(enumerate(p))):
        acc = {}
        for _ in range(NITER):
            args = [BIN, pp, random.randint(1, 10**6), tp]
            sargs = [str(a) for a in args]
            r = subprocess.run(sargs, capture_output=True, check=True)
            t = r.stdout.decode().strip()
            kv = {}
            try:
                for l in t.split('\n'):
                    l = l.split('\t')
                    kv[l[0]] = int(l[1])
            except Exception as e:
                print(args, sargs, t)
                break

            for k, v in kv.items():
                acc[k] = acc.get(k, 0) + v

        ber[tp, i] = acc['n_errors_total']/acc['n_bits_total']
        block_err[tp, i] = acc['block_err']/NITER
        ber_raw[tp, i] = acc['n_errors_raw']/acc['n_bits_total_f']
        if tp == 0:
            ber_c1[i] = acc['n_errors_c1']/acc['n_bits_c1']
            ber_c2[i] = acc['n_errors_c2']/acc['n_bits_c2']

fig, ax = plt.subplots(2, 3, dpi = 300)

ax[0][0].plot(p, ber[0, :], label='Total BER')
ax[0][0].plot(p, ber_raw[0, :], label='Raw BER', c='gray')
ax[0][0].plot(p, ber_c1, label='Class 1 BER')
ax[0][0].plot(p, ber_c2, label='Class 2 BER')
ax[0][0].legend()
ax[0][0].set_xlabel('Bit flip probability')
ax[0][0].set_ylabel('BER')
ax[0][0].set_title('TCH/FS')

ax[1][0].plot(p, 100*block_err[0, :], label='Failed blocks', c='red')
ax[1][0].legend()
ax[1][0].set_xlabel('Bit flip probability')
ax[1][0].set_ylabel('Percent')
ax[1][0].set_title('Failed frames')


ax[0][1].plot(p, ber[1, :], label='Total BER')
ax[0][1].plot(p, ber_raw[1, :], label='Raw BER', c='gray')
ax[0][1].legend()
ax[0][1].set_xlabel('Bit flip probability')
ax[0][1].set_ylabel('BER')
ax[0][1].set_title('CS-3')

ax[1][1].plot(p, 100*block_err[1, :], label='Failed blocks', c='red')
ax[1][1].legend()
ax[1][1].set_xlabel('Bit flip probability')
ax[1][1].set_ylabel('Percent')
ax[1][1].set_title('Failed frames')


ax[0][2].plot(p, ber[2, :], label='Total BER')
ax[0][2].plot(p, ber_raw[2, :], label='Raw BER', c='gray')
ax[0][2].legend()
ax[0][2].set_xlabel('Bit flip probability')
ax[0][2].set_ylabel('BER')
ax[0][2].set_title('MCS-5 (no header flips)')

ax[1][2].plot(p, 100*block_err[2, :], label='Failed blocks', c='red')
ax[1][2].legend()
ax[1][2].set_xlabel('Bit flip probability')
ax[1][2].set_ylabel('Percent')
ax[1][2].set_title('Failed frames')

fig.tight_layout()
fig.savefig(OUT)
