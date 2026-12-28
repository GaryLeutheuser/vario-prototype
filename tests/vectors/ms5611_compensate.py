# Independent MS5611 compensation (datasheet p.7-8, including the second-order
# flow chart), used to generate expected values for tests/test_ms5611.c.
# Python integers don't overflow, so this can't share the C code's 32/64-bit
# bugs. It reproduces the datasheet example exactly (first line of output).
#
# Run: python3 tests/vectors/ms5611_compensate.py
#
# tdiv = C's "/" (truncate toward zero), not Python's floor "//". The two
# differ for negative values, which the cold cases have (dT < 0).
def tdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q

C = [0, 40127, 36924, 23317, 23282, 33464, 28312, 0]
D1 = 9085466

def comp(d2, d1=D1):
    dT = d2 - C[5] * 256
    temp = 2000 + tdiv(dT * C[6], 2**23)
    off = C[2] * 2**16 + tdiv(C[4] * dT, 2**7)
    sens = C[1] * 2**15 + tdiv(C[3] * dT, 2**8)
    t2 = off2 = sens2 = 0
    if temp < 2000:
        t2 = tdiv(dT * dT, 2**31)
        off2 = tdiv(5 * (temp - 2000)**2, 2)
        sens2 = tdiv(5 * (temp - 2000)**2, 4)
        if temp < -1500:
            off2 += 7 * (temp + 1500)**2
            sens2 += tdiv(11 * (temp + 1500)**2, 2)
    T = temp - t2
    o, s = off - off2, sens - sens2
    p = tdiv(tdiv(d1 * s, 2**21) - o, 2**15)
    return dict(d2=d2, dT=dT, temp1=temp, T2=t2, OFF=off, OFF2=off2,
                SENS=sens, SENS2=sens2, TEMP=T, P=p)

def d2_for(temp_c100):
    return C[5] * 256 + round((temp_c100 - 2000) * 2**23 / C[6])

print("check datasheet:", comp(8569150))
for t in (500, -2500):
    print(t, comp(d2_for(t)))
for dT in (-296, -297):
    print("boundary dT", dT, comp(C[5] * 256 + dT))
