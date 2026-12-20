"""One-axis bloom study. Run with Python 3. No game data or graphics API needed."""

from collections import defaultdict
from math import comb, floor, isclose
from statistics import mean


def taps():
    # The two AGL blur programs use seven bilinear fetches per axis.
    # Their vertex programs round the three positive offsets slightly.
    yield 0, 924 / 4096
    for sign in (-1, 1):
        for x, weight in ((1.3846, 1287), (3.23077, 286), (5.0769, 13)):
            yield sign * x, weight / 4096


def sparse(scale):
    result = defaultdict(float)
    for x, value in taps():
        left = floor(x * scale)
        f = x * scale - left
        result[left] += value * (1 - f)
        result[left + 1] += value * f
    return result


def linear(values, x):
    i = floor(x)
    return values.get(i, 0) * (1 - (x - i)) + values.get(i + 1, 0) * (x - i)


def dense(scale):
    # Subdivide the original *bilinearly reconstructed* impulse response.
    # Dividing by scale preserves the total for an integer subdivision.
    base = sparse(1)
    return {i: linear(base, i / scale) / scale for i in range(1 - 7 * scale, 7 * scale)}


def paired(weights):
    # Adjacent positive coefficients share one linear lookup.
    for i in range(min(weights), max(weights) + 1, 2):
        a, b = weights[i], weights.get(i + 1, 0)
        if a + b:
            yield i + b / (a + b), a + b


def aperture(scale, start, width, continuous):
    # A white slit through a dark wall. Coordinates in original scene pixels.
    # Each guest pixel stores coverage. For a uniform vertical stripe,
    # the 4x4 extract reduces to two horizontal bilinear reads. Use unit
    # luminance gain, a neutral second input and no clipping or exposure.
    coverage = {i: max(0, min(i + 1, start + width) - max(i, start))
                for i in range(floor(start), floor(start + width) + 1)}
    out = {}
    for j in range(-4 * scale, 5 * scale):
        center = (j + 0.5) * 4 / scale - 0.5
        if continuous:
            # Same four-pixel footprint, continuous endpoints. In this
            # binary scene the integral is just the length of the overlap.
            edge = center + 0.5
            color = max(0, min(edge + 2, start + width) - max(edge - 2, start)) / 4
        else:
            color = (linear(coverage, center - 1) + linear(coverage, center + 1)) / 2
        out[j] = color * color  # extracted colour times luminance
    return out


def response(scale, start, width, continuous):
    src = aperture(scale, start, width, continuous)
    blur = dense(scale)
    # Bilinear reconstruction at the centre of the slit, plus total energy.
    midpoint = (start + width / 2) * scale / 4 - 0.5
    center = sum(w * linear(src, midpoint - i) for i, w in blur.items())
    return center, sum(src.values()) / scale


def swing(xs):
    return (max(xs) - min(xs)) / mean(xs)


def main():
    base = sparse(1)
    assert max(abs(base[i] - comb(12, i + 6) / 4096) for i in range(-6, 7)) < 0.00001
    print("scale   gaps in sparse filter   paired dense reads   max profile error")
    for scale in (1, 2, 3, 4):
        fine = dense(scale)
        assert isclose(sum(fine.values()), 1)
        assert all(isclose(fine[i], fine[-i]) and w > 0 for i, w in fine.items())
        assert all(fine[i] >= fine[i + 1] for i in range(max(fine)))
        check = defaultdict(float)
        for x, value in paired(fine):
            i = floor(x)
            check[i] += value * (1 - (x - i))
            check[i + 1] += value * (x - i)
        err = max(abs(linear(base, j / 64) - scale * linear(check, j * scale / 64))
                  for j in range(-448, 449))
        assert err < 1e-12
        old = sparse(scale)
        holes = sum(old[i] == 0 for i in range(min(old), max(old) + 1))
        print(f"{scale:>4}x {holes:>23} {len(list(paired(fine))):>20} {err:>19.2g}")

    print("slit width   scale   extract   centre swing/mean   energy swing/mean   mean energy vs 1x")
    for width in (1, 2, 4, 8):
        for scale, continuous in ((1, False), (2, False), (3, False), (3, True), (4, False), (4, True)):
            # Move over one original bloom cell in thirds of a scene pixel.
            center, energy = zip(*(response(scale, phase / 3, width, continuous) for phase in range(12)))
            if scale == 1:
                stock = mean(energy)
                baseline = swing(center)
                for phase in range(12):
                    exact = response(1, phase / 3, width, True)
                    assert isclose(center[phase], exact[0]) and isclose(energy[phase], exact[1])
            if continuous:
                assert swing(center) < baseline
                assert abs(mean(energy) / stock - 1) < 0.02
            mode = "box" if continuous else "grid"
            print(f"{width:>10} {scale:>6}x {mode:>9} {swing(center):>19.2%} {swing(energy):>19.2%} {mean(energy)/stock:>20.2%}")


if __name__ == "__main__":
    main()
