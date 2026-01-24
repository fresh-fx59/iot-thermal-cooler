# Incident Report: v0.1.12 Boot Failure and Hardware Fix

**Date:** 2026-01-25
**Severity:** Critical - Device bricked
**Status:** Root cause identified, hardware fix designed

---

## Summary

Firmware v0.1.12 attempted to fix 4-pin PWM fan speed control by inverting PWM values. The firmware worked correctly after OTA update but caused NodeMCU to fail on power cycle, entering an unrecoverable boot loop that prevented both USB and OTA firmware updates.

---

## Timeline

1. **Initial Problem:** Dashboard fan speed control inverted - setting speed to 10 caused max RPM
2. **v0.1.12 Change:** Added PWM inversion in `setFanOperation()`:
   ```cpp
   int invertedSpeed = (speed > 0) ? (255 - speed) : 255;
   analogWrite(FAN_PWM_PIN, invertedSpeed);
   // When fan off: analogWrite(FAN_PWM_PIN, 255);  // ← FATAL
   ```
3. **Immediate Result:** OTA update succeeded, device continued working normally
4. **After Power Cycle:** Device failed to boot properly
   - Fan started spinning at low speed (unexpected behavior)
   - Blue LED constantly on
   - Serial output showed garbage/boot loop data
   - Could not enter flash mode via USB or FTDI programmer
   - WiFi never initialized
5. **v0.1.13:** Reverted PWM inversion, but device already bricked
6. **Recovery Attempts Failed:** Device unrecoverable, declared dead

---

## Root Cause Analysis

### Why v0.1.12 worked after OTA but failed after power cycle

**After OTA (working):**
- Firmware transitioned smoothly from v0.1.11 state
- GPIO pins already initialized in safe states
- Optocoupler and MOSFET under software control

**After power cycle (failed):**
1. **Boot sequence vulnerability exposed:**
   - D8 (GPIO15) **MUST be LOW** during ESP8266 boot (hardware requirement)
   - This means PC817 optocoupler is **always OFF** during boot
   - GPIO pins are uninitialized/floating for several milliseconds
   - Fan may have residual +12V on PWM line

2. **Backfeed during boot window:**
   - Optocoupler OFF (D8 LOW during boot)
   - Fan ground still connected via MOSFET initial state
   - D5/D4 uninitialized → vulnerable to +12V backfeed
   - Possible voltage spike damaged ESP8266 or corrupted flash

3. **v0.1.12 change made it worse:**
   - Setting `analogWrite(FAN_PWM_PIN, 255)` when fan off
   - If this executed before optocoupler powered up, created conflict
   - Boot-time GPIO conflict → crash loop → watchdog reset → repeat

### Why original speed control was inverted

**Misdiagnosis:** Initially thought optocoupler inverted PWM signal, leading to PWM inversion attempt.

**Actual cause:** Unknown - needs investigation with new hardware. Possible causes:
- Fan configuration issue (4-pin PWM fans expect specific signal characteristics)
- Incorrect pull-up/pull-down on PWM line
- Timing issues in PWM generation
- Dashboard UI bug (sending inverted values)

---

## Hardware Vulnerability

### Current Design (Low-Side Switching):
```
+12V ──────────┬─────> Fan +12V (always present when powered)
               │
               Fan PWM ←─[PC817 opto]←─ D5/D8 (ESP8266)
               │
               Fan GND
               │
           [N-MOSFET] ← D3 (ESP8266 controls)
               │
              GND
```

**Problem:**
- When MOSFET OFF: Fan +12V still present, but ground disconnected
- Fan PWM line can have voltage → backfeed risk through optocoupler or direct GPIO
- During boot: D8 LOW (required) → optocoupler OFF → no isolation → vulnerable
- Low-side switching creates floating ground reference issues

---

## Proposed Hardware Fix: High-Side Switching with Optocoupler

### New Design (High-Side Switching):
```
ESP8266 D8 ──[220Ω]─── PC817 LED Anode
                       PC817 LED Cathode ── GND

+12V ───[10kΩ]───┬─── P-MOSFET Gate (IRF9540N)
                 │
            PC817 Collector

            PC817 Emitter ── GND

+12V ── P-MOSFET Source
        P-MOSFET Drain ──┬─── Fan +12V
                         └─── Pump +12V (optional)

Fan GND ── GND (permanently connected)
Fan PWM ── (optocoupler for PWM signal, if needed)
```

### Why This Solves The Problem:

✅ **Safe boot default:**
- D8 LOW during boot → Optocoupler OFF → P-MOSFET OFF
- Fan has **zero power** during entire boot sequence
- No +12V means **no backfeed possible**

✅ **Stable ground reference:**
- Fan ground permanently connected to system ground
- No floating voltages during power transitions
- Clean signal reference for PWM

✅ **Complete isolation:**
- Optocoupler provides galvanic isolation between 3.3V and 12V domains
- ESP8266 cannot see any 12V side voltage spikes

✅ **Software compatible:**
- D8 HIGH = Fan powered (same as before)
- D8 LOW = Fan unpowered (same as before)
- No firmware changes needed for safety logic

### Implementation Options:

**Option A: Fan only (minimal change)**
- Keep existing N-channel MOSFET for pump (low-side)
- Add P-channel MOSFET + optocoupler for fan (high-side)
- Requires: 1× IRF9540N, 1× PC817, 1× 10kΩ resistor, 1× 220Ω resistor

**Option B: Both fan and pump (cleanest)**
- Replace all low-side switching with high-side
- Use dual optocoupler (TLP291-4) or two PC817s
- Eliminates all floating ground issues

**Option C: Quick test with relay**
- Use 5V relay module on +12V line
- Validates high-side switching concept before MOSFET redesign

### Additional Protection (Defense in Depth):

Even with high-side switching, add these for robustness:
1. **10kΩ pull-down on D5** → Keeps GPIO LOW when floating
2. **3.3V Zener diode on D5/D4** → Clamps any overvoltage
3. **1kΩ series resistor** → Current limiting

---

## Lessons Learned

### 🔴 Critical Mistakes:

1. **Assumed optocoupler inverted signal** without proper testing/verification
2. **Did not consider boot-time GPIO states** when making firmware changes
3. **Changed PWM behavior** without understanding root cause of speed inversion
4. **Did not recognize low-side switching vulnerability** in hardware design
5. **No hardware protection** against boot-time backfeed (Zener diodes, pull-downs)

### ✅ Key Learnings:

1. **Boot safety is paramount:**
   - ESP8266 boot pins (GPIO0, GPIO2, GPIO15) have strict requirements
   - Hardware MUST be safe in worst-case boot states
   - Software initialization happens too late to protect against boot-time issues

2. **Low-side switching is problematic:**
   - Creates floating ground when MOSFET off
   - Loads can have residual voltages
   - High-side switching is safer for inductive loads

3. **Optocouplers are critical protection:**
   - But only when powered ON
   - Must account for boot time when optocoupler is OFF
   - Need hardware protection as backup

4. **Power cycle testing is essential:**
   - OTA updates mask boot-time problems
   - Always test: cold boot, warm boot, power cycle
   - Test with hardware connected in realistic configuration

5. **4-pin PWM fans are NOT voltage controlled:**
   - They expect standard PWM on dedicated PWM pin
   - +12V should be constant, PWM signal varies duty cycle
   - Do NOT invert PWM values

### 📋 Best Practices Going Forward:

1. **Hardware changes first** for safety-critical issues
2. **Test extensively** before deploying firmware that changes GPIO behavior
3. **Document hardware protection mechanisms** clearly in code comments
4. **Use high-side switching** for safety-critical loads
5. **Add redundant protection:** Zeners, pull-downs, current limiting
6. **Version control hardware changes** alongside firmware versions

---

## Action Items

### Immediate (with new NodeMCU):

- [ ] Implement high-side switching with P-channel MOSFET + optocoupler
- [ ] Add pull-down resistors on D5, D4
- [ ] Add 3.3V Zener diodes on D5, D4
- [ ] Update wiring diagram in README.md
- [ ] Test cold boot 10+ times before deploying

### Firmware (after hardware fix):

- [ ] Add explicit GPIO initialization order in setup()
- [ ] Set safe states BEFORE pinMode() calls
- [ ] Add boot delay before GPIO configuration
- [ ] Investigate actual root cause of PWM speed inversion
- [ ] Add firmware version check in OTA to prevent downgrades

### Documentation:

- [x] Document optocoupler protection mechanism in CLAUDE.md (v0.1.14)
- [ ] Add hardware version tracking (HW v1.0, v2.0, etc.)
- [ ] Create wiring diagram for high-side switching
- [ ] Document safe GPIO states during boot
- [ ] Add troubleshooting section to README

---

## Technical Details

### ESP8266 Boot Mode Requirements:

| GPIO | Boot Mode | Normal Operation |
|------|-----------|------------------|
| GPIO0 (D3) | HIGH | Any |
| GPIO2 (D4) | HIGH | Any |
| GPIO15 (D8) | LOW | Any |

**Critical:** GPIO15 (D8/OPTO_ANODE) MUST be LOW during boot, meaning optocoupler is always OFF during the vulnerable boot window.

### Boot Sequence Timing:

1. **0ms:** Power applied, capacitors charging
2. **0-10ms:** Boot ROM reads strapping pins (GPIO0, GPIO2, GPIO15)
3. **10-50ms:** Boot ROM loads bootloader from flash
4. **50-200ms:** SDK initialization, WiFi radio initialization
5. **200-500ms:** `setup()` function runs, GPIO configured
6. **500ms+:** `loop()` running, normal operation

**Vulnerable window:** 0-500ms where GPIO states are undefined or boot-constrained.

### Serial Data from Boot Loop:

```
00000000: b0d1 f0c3 b0b0 b0d0 f0e2 c0d0 e0b0 b0d0  ................
00000010: d1b0 c3b0 b0b0 d0d1 e0c3 b0d0 b0d1 d1b0  ................
```

This garbage data indicates continuous crash/reboot cycle, not corrupted serial communication. ESP8266 was repeatedly trying to boot, crashing, watchdog reset, repeat.

---

## References

- [ESP8266 Boot Mode Selection](https://github.com/espressif/esptool/wiki/ESP8266-Boot-Mode-Selection)
- [PC817 Optocoupler Datasheet](https://www.vishay.com/docs/83708/pc817.pdf)
- [IRF9540N P-Channel MOSFET Datasheet](https://www.infineon.com/dgdl/irf9540npbf.pdf)
- [4-Pin PWM Fan Specification](https://www.intel.com/content/www/us/en/support/articles/000055241/intel-nuc.html)

---

## Git History

- v0.1.11: Last working version (before PWM inversion attempt)
- v0.1.12: PWM inversion added (worked after OTA, failed after power cycle) - **FATAL**
- v0.1.13: Reverted PWM inversion (too late, device already bricked)
- v0.1.14: Documentation updates (CLAUDE.md, README.md, this incident report)
- v0.2.0: (Planned) Hardware v2.0 with high-side switching

---

## Conclusion

The v0.1.12 incident revealed a fundamental hardware vulnerability in the low-side MOSFET switching design. While the immediate trigger was PWM inversion code, the root cause is the unsafe boot-time behavior inherent in disconnecting the ground path.

**The solution is hardware redesign:** High-side switching with optocoupler-driven P-channel MOSFET eliminates the backfeed risk by ensuring the fan has zero power during boot, making the system fail-safe by default.

This incident demonstrates that safety-critical systems require defense-in-depth: software logic, hardware protection, and safe default states that don't rely on software initialization.

---

**Document Version:** 1.0
**Last Updated:** 2026-01-25
**Author:** Post-mortem analysis with Claude Sonnet 4.5
