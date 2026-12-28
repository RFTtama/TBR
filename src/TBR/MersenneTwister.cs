namespace TBR;

/// <summary>
/// MT19937 (mt19937ar) の移植。旧C版と同じ乱数列を再現する。
/// Original: Makoto Matsumoto and Takuji Nishimura, BSD-style license
/// (旧 MT.h の著作権表示を参照)。再配布時は表示を保持すること。
/// </summary>
public sealed class MersenneTwister
{
    private const int N = 624;
    private const int M = 397;
    private const uint MatrixA = 0x9908b0dfu;
    private const uint UpperMask = 0x80000000u;
    private const uint LowerMask = 0x7fffffffu;

    private readonly uint[] _mt = new uint[N];
    private int _mti = N + 1;

    public void Seed(uint seed)
    {
        _mt[0] = seed;
        for (_mti = 1; _mti < N; _mti++)
        {
            _mt[_mti] = unchecked(1812433253u * (_mt[_mti - 1] ^ (_mt[_mti - 1] >> 30)) + (uint)_mti);
        }
    }

    public uint NextUInt32()
    {
        uint y;
        if (_mti >= N)
        {
            if (_mti == N + 1) Seed(5489u);
            int kk;
            for (kk = 0; kk < N - M; kk++)
            {
                y = (_mt[kk] & UpperMask) | (_mt[kk + 1] & LowerMask);
                _mt[kk] = _mt[kk + M] ^ (y >> 1) ^ ((y & 1u) != 0 ? MatrixA : 0u);
            }
            for (; kk < N - 1; kk++)
            {
                y = (_mt[kk] & UpperMask) | (_mt[kk + 1] & LowerMask);
                _mt[kk] = _mt[kk + M - N] ^ (y >> 1) ^ ((y & 1u) != 0 ? MatrixA : 0u);
            }
            y = (_mt[N - 1] & UpperMask) | (_mt[0] & LowerMask);
            _mt[N - 1] = _mt[M - 1] ^ (y >> 1) ^ ((y & 1u) != 0 ? MatrixA : 0u);
            _mti = 0;
        }
        y = _mt[_mti++];
        y ^= y >> 11;
        y ^= (y << 7) & 0x9d2c5680u;
        y ^= (y << 15) & 0xefc60000u;
        y ^= y >> 18;
        return y;
    }
}

/// <summary>旧 randnum(): value&gt;0 のとき raw % value、そうでなければ乱数を消費せず0。</summary>
public sealed class GameRandom
{
    private readonly MersenneTwister _mt = new();
    private readonly Func<uint>? _source;

    public GameRandom(Func<uint>? source = null) => _source = source;

    public void Seed(uint seed) => _mt.Seed(seed);

    public int Next(int value)
    {
        if (value <= 0) return 0;
        uint raw = _source?.Invoke() ?? _mt.NextUInt32();
        return (int)(raw % (uint)value);
    }
}
