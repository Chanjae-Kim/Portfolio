namespace FrameCodec;

/// <summary>
/// CRC-16/MODBUS 계산기 (다항식 0xA001, 초기값 0xFFFF).
/// 장비 통신 프레임의 무결성 검사에 흔히 쓰는 방식이라 예시 프레임에도 그대로 사용한다.
/// </summary>
public static class Crc16
{
    /// <summary>바이트 구간의 CRC-16/MODBUS 값을 계산한다.</summary>
    public static ushort Compute(ReadOnlySpan<byte> data)
    {
        ushort crc = 0xFFFF;
        foreach (byte b in data)
        {
            crc ^= b;
            for (int i = 0; i < 8; i++)
            {
                // 최하위 비트가 1이면 오른쪽 시프트 후 다항식과 XOR, 아니면 시프트만 한다
                crc = (crc & 1) != 0 ? (ushort)((crc >> 1) ^ 0xA001) : (ushort)(crc >> 1);
            }
        }
        return crc;
    }
}
