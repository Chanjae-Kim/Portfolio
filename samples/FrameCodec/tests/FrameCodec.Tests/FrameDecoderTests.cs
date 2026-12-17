using FrameCodec;
using Xunit;

namespace FrameCodec.Tests;

/// <summary>현장 통신에서 실제로 생기는 수신 패턴별로 디코더 동작을 검증한다.</summary>
public class FrameDecoderTests
{
    private static readonly Frame Sample1 = new(0x10, new byte[] { 1, 2, 3 });
    private static readonly Frame Sample2 = new(0x20, new byte[] { 0xAA, Frame.Stx, Frame.Etx, 0xBB }); // DATA 안에 STX/ETX 값 포함

    [Fact]
    public void Crc16_matches_known_modbus_vector()
    {
        // Modbus 표준 예: 01 03 00 00 00 0A → 전송 바이트 C5 CD (하위 바이트 먼저) = 값 0xCDC5
        Assert.Equal(0xCDC5, Crc16.Compute(new byte[] { 0x01, 0x03, 0x00, 0x00, 0x00, 0x0A }));
    }

    [Fact]
    public void Decodes_single_complete_frame()
    {
        var decoder = new FrameDecoder();
        var frames = decoder.Feed(Sample1.Encode());
        Assert.Equal(new[] { Sample1 }, frames);
        Assert.Equal(0, decoder.DiscardedBytes);
    }

    [Fact]
    public void Decodes_frame_split_into_single_bytes()
    {
        // 최악의 분할 수신: 1바이트씩 도착
        var decoder = new FrameDecoder();
        var result = new List<Frame>();
        foreach (byte b in Sample2.Encode())
            result.AddRange(decoder.Feed(new[] { b }));
        Assert.Equal(new[] { Sample2 }, result);
    }

    [Fact]
    public void Decodes_multiple_frames_merged_in_one_read()
    {
        var decoder = new FrameDecoder();
        var merged = Sample1.Encode().Concat(Sample2.Encode()).Concat(Sample1.Encode()).ToArray();
        Assert.Equal(new[] { Sample1, Sample2, Sample1 }, decoder.Feed(merged));
    }

    [Fact]
    public void Skips_garbage_before_frame()
    {
        var decoder = new FrameDecoder();
        var input = new byte[] { 0xFF, 0x00, 0x7E }.Concat(Sample1.Encode()).ToArray();
        Assert.Equal(new[] { Sample1 }, decoder.Feed(input));
        Assert.Equal(3, decoder.DiscardedBytes);
    }

    [Fact]
    public void Drops_corrupted_frame_and_recovers_on_next()
    {
        // maxBodyLength 를 프로토콜 최대값(여기선 64)으로 좁혀야, 손상 데이터 속 가짜 STX 의
        // 엉뚱한 LEN(수백~수천)을 즉시 거부하고 다음 정상 프레임을 찾을 수 있다
        var decoder = new FrameDecoder(maxBodyLength: 64);
        var broken = Sample1.Encode();
        broken[4] ^= 0xFF; // DATA 한 바이트 손상 → CRC 불일치
        var input = broken.Concat(Sample2.Encode()).ToArray();

        Assert.Equal(new[] { Sample2 }, decoder.Feed(input));
        Assert.Equal(broken.Length, decoder.DiscardedBytes);
    }

    [Fact]
    public void False_stx_with_large_length_waits_until_reset()
    {
        // 길이 제한이 넉넉하면 가짜 STX 가 뒤 프레임을 붙잡고 기다린다 → 수신 공백 타임아웃에서 Reset 으로 복구
        var decoder = new FrameDecoder(maxBodyLength: 4096);
        var fake = new byte[] { Frame.Stx, 0x01, 0x00 };   // LEN=256 인 가짜 헤더
        Assert.Empty(decoder.Feed(fake.Concat(Sample1.Encode()).ToArray()));

        decoder.Reset();
        Assert.Equal(new[] { Sample1 }, decoder.Feed(Sample1.Encode()));
    }

    [Fact]
    public void Rejects_oversized_length_without_waiting_forever()
    {
        // LEN 이 최대치를 넘는 가짜 STX 뒤에 정상 프레임이 오면, 가짜는 건너뛰고 정상 프레임을 찾아야 한다
        var decoder = new FrameDecoder(maxBodyLength: 16);
        var input = new byte[] { Frame.Stx, 0xFF, 0xFF }.Concat(Sample1.Encode()).ToArray();
        Assert.Equal(new[] { Sample1 }, decoder.Feed(input));
    }

    [Fact]
    public void Keeps_partial_frame_until_rest_arrives()
    {
        var decoder = new FrameDecoder();
        var bytes = Sample2.Encode();
        Assert.Empty(decoder.Feed(bytes.AsSpan(0, 5)));
        Assert.Equal(new[] { Sample2 }, decoder.Feed(bytes.AsSpan(5)));
    }
}
