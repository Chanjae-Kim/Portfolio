namespace FrameCodec;

/// <summary>
/// 장비와 주고받는 바이너리 프레임 한 개.
///
/// 와이어 형식 (빅엔디언):
/// <code>
/// | STX(0x02) | LEN(2) | CMD(1) | DATA(LEN-1) | CRC16(2) | ETX(0x03) |
/// </code>
/// - LEN  : CMD + DATA 의 바이트 수
/// - CRC16: LEN ~ DATA 구간의 CRC-16/MODBUS 값 (하위 바이트 먼저)
/// </summary>
public sealed record Frame(byte Command, byte[] Data)
{
    public const byte Stx = 0x02;
    public const byte Etx = 0x03;

    /// <summary>STX + LEN(2) — 본문 앞에 오는 헤더 크기</summary>
    public const int HeaderSize = 3;

    /// <summary>CRC(2) + ETX — 본문 뒤에 오는 트레일러 크기</summary>
    public const int TrailerSize = 3;

    /// <summary>프레임을 와이어 형식 바이트 배열로 만든다.</summary>
    public byte[] Encode()
    {
        int bodyLength = 1 + Data.Length;           // CMD + DATA
        if (bodyLength > ushort.MaxValue)
            throw new InvalidOperationException("DATA 가 너무 커서 LEN(2바이트)에 담을 수 없습니다.");

        var buffer = new byte[HeaderSize + bodyLength + TrailerSize];
        buffer[0] = Stx;
        buffer[1] = (byte)(bodyLength >> 8);        // LEN 상위 바이트
        buffer[2] = (byte)bodyLength;               // LEN 하위 바이트
        buffer[3] = Command;
        Data.CopyTo(buffer, 4);

        // CRC 는 LEN 부터 DATA 끝까지 계산한다 (STX 제외)
        ushort crc = Crc16.Compute(buffer.AsSpan(1, 2 + bodyLength));
        int crcPos = HeaderSize + bodyLength;
        buffer[crcPos] = (byte)crc;                 // CRC 하위 바이트 먼저 (Modbus 관례)
        buffer[crcPos + 1] = (byte)(crc >> 8);
        buffer[crcPos + 2] = Etx;
        return buffer;
    }

    // record 의 기본 Equals 는 배열을 참조로 비교하므로, 테스트 편의를 위해 내용 비교로 바꾼다
    public bool Equals(Frame? other) =>
        other is not null && Command == other.Command && Data.AsSpan().SequenceEqual(other.Data);

    public override int GetHashCode() => HashCode.Combine(Command, Data.Length);
}
