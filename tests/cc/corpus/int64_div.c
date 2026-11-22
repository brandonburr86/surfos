/* int64_div: / and % on long long and unsigned long long, which the compiler leaves to libcc.a
   (__divdi3, __moddi3, __udivdi3, __umoddi3): each edge against each, then a few in full. */
#include <stdio.h>

static const unsigned long long edge[] = {
    1ull, 2ull, 3ull, 7ull, 10ull, 255ull, 256ull, 65535ull, 65536ull, 1000000007ull,
    0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000001ull, 0x123456789ABCDEFull,
    0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0x8000000000000001ull, 0xFFFFFFFF00000000ull,
    0xFFFFFFFFFFFFFFFEull, 0xFFFFFFFFFFFFFFFFull, 10000000000000000000ull, 0ull
};

#define N ((int)(sizeof(edge) / sizeof(edge[0])))

static unsigned long long mix(unsigned long long sum, unsigned long long v) {
    return (sum << 7 | sum >> 57) ^ v;
}

int main(void) {
    unsigned long long usum = 0, ssum = 0;
    int i, j, pairs = 0;

    for(i = 0; i < N; i++)
        for(j = 0; j < N; j++) {
            unsigned long long n = edge[i], d = edge[j];
            long long sn = (long long)n, sd = (long long)d;
            if(d == 0) continue;
            usum = mix(mix(usum, n / d), n % d);
            if(n / d * d + n % d != n) printf("unsigned: 0x%llx / 0x%llx does not multiply back\n", n, d);
            if(sn == (long long)0x8000000000000000ull && sd == -1) continue;     /* no long long holds it */
            ssum = mix(mix(ssum, (unsigned long long)(sn / sd)), (unsigned long long)(sn % sd));
            if(sn / sd * sd + sn % sd != sn) printf("signed: %lld / %lld does not multiply back\n", sn, sd);
            pairs++;
        }
    printf("%d pairs: unsigned %016llx, signed %016llx\n", pairs, usum, ssum);

    for(i = 0; i < N; i += 5) {
        unsigned long long n = edge[N - 2 - i % 3], d = edge[i];
        long long sn = -(long long)edge[15], sd = (long long)edge[i];
        printf("%llu / %llu = %llu rest %llu\n", n, d, n / d, n % d);
        printf("%lld / %lld = %lld rest %lld\n", sn, sd, sn / sd, sn % sd);
        printf("%lld / %lld = %lld rest %lld\n", sn, -sd, sn / -sd, sn % -sd);
    }
    {
        long long a = -7, b = 2;
        unsigned long long c = 7;
        printf("%lld %lld %lld %lld\n", a / b, a % b, -a / b, a / -b);
        printf("%llu %llu\n", (unsigned long long)a / c, (unsigned long long)a % c);
        a /= b;
        c %= 4;
        printf("%lld %llu\n", a, c);
    }
    return 0;
}
