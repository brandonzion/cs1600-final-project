#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <Arduino.h>
#include "../shared/engine_can.h"
#include "../shared/capstone/uart_bitstream.h"
#include "../shared/capstone/reliable_uart.h"

// Transfers bytes from src.written to dst.rx with optional bit corruption or packet drop
static size_t transferWithFaults(Stream &src, Stream &dst, bool corruptOneBit, bool dropPacket) {
    size_t count = src.written.size();
    if (count == 0) return 0;

    if (!dropPacket) {
        std::vector<uint8_t> wire = src.written;
        if (corruptOneBit && wire.size() > 2) {
            wire[wire.size() / 2] ^= 0x04; // inject single-bit error mid-packet
        }
        dst.rx.insert(dst.rx.end(), wire.begin(), wire.end());
    }
    src.written.clear();
    return count;
}

static void runReliabilityBenchmark() {
    Stream txPort, rxPort;
    UARTBitstream txLink(txPort), rxLink(rxPort);

    const uint32_t ACK_TIMEOUT_MS = 25;
    ReliableUART sender(txLink, ACK_TIMEOUT_MS, ReliableUART::DEFAULT_MAX_RETRIES);
    ReliableUART receiver(rxLink, ACK_TIMEOUT_MS, ReliableUART::DEFAULT_MAX_RETRIES);

    const uint32_t TOTAL_FRAMES = 100;
    const uint32_t NOMINAL_WIRE_MS = 2; // ~1.5-2 ms serialization time at 115200 baud

    uint32_t delivered = 0;
    uint32_t corruptedInjected = 0;
    uint32_t droppedInjected = 0;
    uint32_t retransmissions = 0;
    uint64_t totalLatencyMs = 0;
    uint32_t maxLatencyMs = 0;

    std::printf("\n=== ReliableUART Fault-Injection & Telemetry Benchmark ===\n");
    std::printf("Target frames: %u | Simulated link: 115200 baud | ACK RTO: %u ms\n\n",
                TOTAL_FRAMES, ACK_TIMEOUT_MS);

    for (uint32_t i = 0; i < TOTAL_FRAMES; ++i) {
        uint32_t tStart = testClock;
        CANFrame txFrame = encodeEngineState({static_cast<uint16_t>(1000 + i * 50),
                                              static_cast<uint8_t>((i % 6) + 1)});
        assert(sender.send(txFrame, testClock));

        // Inject corruption every 10th frame, full packet drop every 15th frame
        bool injectCorrupt = (i % 10 == 3);
        bool injectDrop    = (i % 15 == 7);

        CANFrame rxFrame = {};
        CANFrame dummy = {};
        bool frameReceived = false;

        if (injectCorrupt) {
            transferWithFaults(txPort, rxPort, /*corrupt=*/true, /*drop=*/false);
            ++corruptedInjected;

            testClock += NOMINAL_WIRE_MS;
            assert(!receiver.poll(testClock, rxFrame)); // CRC/framing must reject corrupted packet
            std::printf("[FRAME %03u] INJECTED BIT CORRUPTION -> CRC rejected frame (seq=%u)\n",
                        i, sender.pendingSequence());
        } else if (injectDrop) {
            transferWithFaults(txPort, rxPort, /*corrupt=*/false, /*drop=*/true);
            ++droppedInjected;
            std::printf("[FRAME %03u] INJECTED PACKET DROP    -> awaiting RTO timeout\n", i);
        } else {
            transferWithFaults(txPort, rxPort, /*corrupt=*/false, /*drop=*/false);
            testClock += NOMINAL_WIRE_MS;
            if (receiver.poll(testClock, rxFrame)) {
                frameReceived = true;
            }
        }

        // Pump retransmission timer and bidirectional ACK loop until acknowledged
        uint32_t guard = 0;
        while (sender.transmissionPending() && guard < 10) {
            // Deliver any queued ACK from receiver back to sender
            if (!rxPort.written.empty()) {
                transferWithFaults(rxPort, txPort, false, false);
                testClock += 1;
            }

            uint8_t retriesBefore = sender.retriesUsed();
            sender.poll(testClock, dummy);

            if (sender.retriesUsed() > retriesBefore) {
                ++retransmissions;
                std::printf("[FRAME %03u] RTO EXPIRED (+%u ms)   -> retransmitting seq=%u (retry %u/%u)\n",
                            i, ACK_TIMEOUT_MS, sender.pendingSequence(),
                            sender.retriesUsed(), ReliableUART::DEFAULT_MAX_RETRIES);

                // Forward retransmitted DATA packet to receiver and process ACK
                transferWithFaults(txPort, rxPort, false, false);
                testClock += NOMINAL_WIRE_MS;
                if (receiver.poll(testClock, rxFrame)) {
                    frameReceived = true;
                }
            } else if (sender.transmissionPending()) {
                // Advance clock to next RTO boundary
                testClock += ACK_TIMEOUT_MS;
            }
            ++guard;
        }

        assert(frameReceived);
        assert(sender.transmitStatus() == ReliableUART::TxStatus::Acknowledged);

        EngineState decoded = {};
        assert(decodeEngineState(rxFrame, decoded));
        assert(decoded.rpm == static_cast<uint16_t>(1000 + i * 50));

        uint32_t latency = testClock - tStart;
        totalLatencyMs += latency;
        if (latency > maxLatencyMs) maxLatencyMs = latency;
        ++delivered;
    }

    double deliveryRate = (100.0 * delivered) / TOTAL_FRAMES;
    double avgLatency   = static_cast<double>(totalLatencyMs) / delivered;

    std::printf("\n--- Verification Summary ---\n");
    std::printf("Frames Sent / Delivered  : %u / %u (%.1f%% delivery rate)\n",
                TOTAL_FRAMES, delivered, deliveryRate);
    std::printf("Corrupted Frames Injected: %u (100%% rejected by CRC)\n", corruptedInjected);
    std::printf("Dropped Frames Injected  : %u (100%% recovered via RTO)\n", droppedInjected);
    std::printf("Total Retransmissions    : %u\n", retransmissions);
    std::printf("Mean / Max Latency       : %.2f ms / %u ms\n", avgLatency, maxLatencyMs);
    std::printf("==========================================================\n\n");
}

int main() {
    runReliabilityBenchmark();
    return 0;
}