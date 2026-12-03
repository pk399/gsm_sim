import numpy as np
import matplotlib.pyplot as plt
import random
import subprocess
from tqdm import tqdm

OUT = './build/plot.png'

BIN = './build/main'
NITER = 500
p = np.linspace(0, .1, 100);
ber = np.zeros(p.shape)
ber_c1 = np.zeros(p.shape)
ber_c2 = np.zeros(p.shape)
block_err = np.zeros(p.shape)

random.seed(42)

for i, pp in tqdm(list(enumerate(p))):
    acc = {}
    for _ in range(NITER):
        args = [BIN, pp, random.randint(1, 10**6)]
        sargs = [str(a) for a in args]
        r = subprocess.run(sargs, capture_output=True)
        t = r.stdout.decode().strip()
        kv = {}
        try:
            for l in t.split('\n'):
                l = l.split('\t')
                kv[l[0]] = int(l[1])
        except Exception as e:
            print(args, sargs, t)
            break

        #if kv['block_err']:
        #    continue

        for k, v in kv.items():
            acc[k] = acc.get(k, 0) + v

    ber[i] = acc['n_errors_total']/acc['n_bits_total']
    ber_c1[i] = acc['n_errors_c1']/acc['n_bits_c1']
    ber_c2[i] = acc['n_errors_c2']/acc['n_bits_c2']
    block_err[i] = acc['block_err']/NITER

fig, ax = plt.subplots(dpi = 300)

ax.plot(p, ber, label='Total BER')
ax.plot(p, ber_c1, label='Class 1 BER')
ax.plot(p, ber_c2, label='Class 2 BER')
#ax.plot(p, block_err, label='Failed blocks')
ax.legend()
ax.set_xlabel('Bit flip probability')
ax.set_ylabel('BER')

fig.tight_layout()
fig.savefig(OUT)
