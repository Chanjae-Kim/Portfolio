namespace FrameCodec;

/// <summary>
/// TCP/시리얼 스트림에서 <see cref="Frame"/> 을 잘라내는 디코더.
///
/// 스트림 통신에서는 "한 번 읽은 바이트 = 프레임 한 개"가 보장되지 않는다.
/// 이 디코더는 현장에서 실제로 겪는 다음 경우를 모두 처리한다.
/// <list type="bullet">
///   <item>프레임이 여러 번에 나뉘어 도착 (분할 수신)</item>
///   <item>프레임 여러 개가 한 번에 도착 (병합 수신)</item>
///   <item>프레임 앞에 쓰레기 바이트가 섞임 → STX 를 다시 찾아 동기화</item>
///   <item>CRC/ETX 불일치 → 해당 STX 한 바이트만 버리고 다음 STX 부터 재탐색</item>
///   <item>비정상적으로 큰 LEN → 메모리 폭주를 막기 위해 프레임으로 인정하지 않음</item>
/// </list>
/// 스레드 안전하지 않다. 연결(세션) 하나당 인스턴스 하나를 쓴다.
/// </summary>
public sealed class FrameDecoder
{
    private readonly int _maxBodyLength;

    // 아직 프레임으로 완성되지 않은 수신 바이트
    private byte[] _buffer = new byte[256];
    private int _count;

    /// <summary>CRC/ETX 오류나 쓰레기 바이트 때문에 버린 바이트 수 (진단용)</summary>
    public long DiscardedBytes { get; private set; }

    /// <param name="maxBodyLength">허용할 CMD+DATA 최대 길이. 넘으면 잘못된 프레임으로 본다.</param>
    public FrameDecoder(int maxBodyLength = 4096)
    {
        if (maxBodyLength < 1) throw new ArgumentOutOfRangeException(nameof(maxBodyLength));
        _maxBodyLength = maxBodyLength;
    }

    /// <summary>
    /// 새로 받은 바이트를 넣고, 완성된 프레임을 모두 돌려준다.
    /// 완성되지 않은 나머지는 다음 호출까지 내부 버퍼에 보관한다.
    /// </summary>
    public IReadOnlyList<Frame> Feed(ReadOnlySpan<byte> received)
    {
        Append(received);
        var frames = new List<Frame>();
        int pos = 0;

        while (true)
        {
            // 1) STX 찾기: 그 앞의 바이트는 쓰레기로 보고 버린다
            int stx = Array.IndexOf(_buffer, Frame.Stx, pos, _count - pos);
            if (stx < 0)
            {
                DiscardedBytes += _count - pos;
                pos = _count;
                break;
            }
            DiscardedBytes += stx - pos;
            pos = stx;

            // 2) 헤더(STX+LEN)가 다 오지 않았으면 다음 수신을 기다린다
            if (_count - pos < Frame.HeaderSize) break;

            int bodyLength = (_buffer[pos + 1] << 8) | _buffer[pos + 2];
            if (bodyLength < 1 || bodyLength > _maxBodyLength)
            {
                // LEN 이 말이 안 되면 이 STX 는 진짜 프레임 시작이 아니다 → 한 바이트 건너뛰고 재탐색
                pos++;
                DiscardedBytes++;
                continue;
            }

            int frameLength = Frame.HeaderSize + bodyLength + Frame.TrailerSize;
            // 3) 프레임 전체가 아직 안 왔으면 기다린다
            if (_count - pos < frameLength) break;

            // 4) CRC 와 ETX 검사
            int crcPos = pos + Frame.HeaderSize + bodyLength;
            ushort expected = (ushort)(_buffer[crcPos] | (_buffer[crcPos + 1] << 8));
            ushort actual = Crc16.Compute(_buffer.AsSpan(pos + 1, 2 + bodyLength));
            bool etxOk = _buffer[crcPos + 2] == Frame.Etx;

            if (expected != actual || !etxOk)
            {
                // 깨진 프레임: 프레임 전체가 아니라 STX 한 바이트만 버린다.
                // DATA 안에 진짜 프레임의 STX 가 숨어 있을 수 있기 때문이다.
                pos++;
                DiscardedBytes++;
                continue;
            }

            // 5) 정상 프레임
            byte command = _buffer[pos + 3];
            byte[] data = _buffer.AsSpan(pos + 4, bodyLength - 1).ToArray();
            frames.Add(new Frame(command, data));
            pos += frameLength;
        }

        Compact(pos);
        return frames;
    }

    /// <summary>
    /// 보관 중인 미완성 바이트를 모두 버린다.
    ///
    /// 손상된 데이터 안의 0x02 가 가짜 STX 로 잡히면, 디코더는 그 가짜 LEN 만큼의 바이트를
    /// 기다리게 된다(스트림만 보고는 가짜인지 알 수 없다). 그래서 호출 측은
    /// "일정 시간 수신이 없으면 Reset" 같은 수신 공백 타임아웃을 함께 둬야 한다.
    /// maxBodyLength 를 프로토콜의 실제 최대값에 맞게 작게 잡을수록 이 대기도 짧아진다.
    /// </summary>
    public void Reset()
    {
        DiscardedBytes += _count;
        _count = 0;
    }

    /// <summary>수신 바이트를 내부 버퍼 뒤에 붙인다. 공간이 모자라면 두 배씩 늘린다.</summary>
    private void Append(ReadOnlySpan<byte> data)
    {
        if (_count + data.Length > _buffer.Length)
        {
            int size = _buffer.Length;
            while (size < _count + data.Length) size *= 2;
            Array.Resize(ref _buffer, size);
        }
        data.CopyTo(_buffer.AsSpan(_count));
        _count += data.Length;
    }

    /// <summary>처리한 앞부분을 지우고 남은 바이트를 버퍼 앞으로 당긴다.</summary>
    private void Compact(int consumed)
    {
        if (consumed == 0) return;
        Buffer.BlockCopy(_buffer, consumed, _buffer, 0, _count - consumed);
        _count -= consumed;
    }
}
