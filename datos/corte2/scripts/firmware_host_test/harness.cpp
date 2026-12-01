// Host-side test harness for source/SOFIA_Camara_Tracking/SOFIA_Tracking/SOFIA_Tracking.ino
// EVIDENCE CLASS: software-tested with Arduino/Wire/Serial stubs on a PC.
// NOT compiled with the ESP32 toolchain; no I2C bus, no PCA9685, no servo is involved.
#include "Arduino.h"
#include "Wire.h"
#include SKETCH_PATH           // the unmodified .ino, passed with -DSKETCH_PATH='"..."'

static void run(uint32_t ms) { for (uint32_t i = 0; i < ms; i++) { g_ms++; loop(); } }
static size_t mark(HardwareSerial& s) { return s.lines.size(); }
static std::vector<std::string> since(HardwareSerial& s, size_t m) { std::vector<std::string> v; for (size_t i = m; i < s.lines.size(); i++) v.push_back(s.lines[i].second); return v; }
static std::string usb(const std::string& c, uint32_t settle = 3) { size_t m = mark(Serial); Serial.inject(c + "\n"); run(settle); auto v = since(Serial, m); std::string r; for (auto& x : v) r += (r.empty() ? "" : " | ") + x; return r; }
static std::string rs(const std::string& c, uint32_t settle = 3) { size_t m = mark(Bus); Bus.inject(c + "\n"); run(settle); auto v = since(Bus, m); std::string r; for (auto& x : v) r += (r.empty() ? "" : " | ") + x; return r.empty() ? "<no reply>" : r; }
static double angle_of(int axis, int count) { double us = count * (PRESCALE + 1) * 1e6 / OSC_HZ[axis]; return (us - CENTER_US[axis]) / US_PER_DEG[axis]; }
static std::string js(const std::string& s) { std::string o; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; } return o; }
static int pca_writes_since(size_t n) { int k = 0; for (size_t i = n; i < Wire.ev.size(); i++) if (Wire.ev[i].ch == 0 && !Wire.ev[i].fullOff) k++; return k; }
static void dump_series(FILE* f, const char* tag, size_t from, uint32_t t0) {
  for (size_t i = from; i < Wire.ev.size(); i++) { auto& e = Wire.ev[i]; if (e.ch != 0 || e.fullOff) continue; int ax = (e.addr == 0x40) ? 0 : 1; fprintf(f, "%s,%u,%s,%d,%.4f\n", tag, e.ms - t0, ax == 0 ? "q1" : "q2", e.count, angle_of(ax, e.count)); }
}

int main(int argc, char** argv) {
  const char* outdir = argc > 1 ? argv[1] : ".";
  std::string csvp = std::string(outdir) + "/fw_pwm_series.csv"; FILE* csv = fopen(csvp.c_str(), "w"); fprintf(csv, "case,t_ms,axis,pca_count,angle_deg\n");
  std::vector<std::pair<std::string, std::string>> R;     // name -> value (json fragments)
  auto add = [&](const std::string& k, const std::string& v) { R.push_back({k, v}); };
  auto Q = [&](const std::string& s) { return "\"" + js(s) + "\""; };

  setup(); run(5);
  add("setup_healthy", healthy ? "true" : "false");
  { std::string s; for (auto& l : Serial.lines) s += l.second + " || "; add("setup_banner", Q(s)); }
  add("prescale", std::to_string(PRESCALE));
  add("pwm_hz_calc", std::to_string(25e6 / (4096.0 * (PRESCALE + 1))));
  add("tick_us", std::to_string(1e6 / (25e6 / (PRESCALE + 1) * 1.0) * (PRESCALE + 1) / (PRESCALE + 1) * 0 + (PRESCALE + 1) / 25.0));
  add("deg_per_count", std::to_string(((PRESCALE + 1) / 25.0) / US_PER_DEG[0]));

  // --- ARM, centre counts
  size_t w0 = Wire.ev.size(); add("ARM_reply", Q(usb("ARM", 25)));
  int c1 = -1, c2 = -1; for (size_t i = w0; i < Wire.ev.size(); i++) { auto& e = Wire.ev[i]; if (e.ch == 0 && !e.fullOff) { if (e.addr == 0x40) c1 = e.count; if (e.addr == 0x41) c2 = e.count; } }
  add("arm_center_counts_q1_q2", "[" + std::to_string(c1) + "," + std::to_string(c2) + "]");
  add("STATUS_after_ARM", Q(usb("STATUS")));

  // --- MOVE profile (rest-to-rest), 1 ms virtual resolution captured from PCA writes
  for (int target : {10, 15}) {
    char cmd[32]; snprintf(cmd, sizeof cmd, "MOVE %d 0", target); size_t w = Wire.ev.size(); uint32_t t0 = g_ms;
    std::string rep = usb(cmd, 2); double vp = vPeak, ta = tAcc, dist = distance; run(1500);
    char tag[32]; snprintf(tag, sizeof tag, "MOVE_%d", target); dump_series(csv, tag, w, t0);
    double tEnd = 0, peakRate = 0, prevA = 0, prevT = 0; bool first = true;
    for (size_t i = w; i < Wire.ev.size(); i++) { auto& e = Wire.ev[i]; if (e.ch != 0 || e.addr != 0x40 || e.fullOff) continue; double a = angle_of(0, e.count), t = (e.ms - t0) / 1000.0; if (!first && t > prevT) peakRate = std::max(peakRate, std::fabs(a - prevA) / (t - prevT)); prevA = a; prevT = t; tEnd = t; first = false; }
    add(std::string(tag) + "_reply", Q(rep)); add(std::string(tag) + "_planned_duration_s", std::to_string(duration)); add(std::string(tag) + "_last_pwm_update_s", std::to_string(tEnd));
    add(std::string(tag) + "_planner_vPeak_deg_s", std::to_string(vp)); add(std::string(tag) + "_planner_tAcc_s", std::to_string(ta)); add(std::string(tag) + "_planner_distance_deg", std::to_string(dist)); add(std::string(tag) + "_final_q1_deg", std::to_string(q[0]));
    usb("MOVE 0 0", 2); run(1500);
  }

  // --- STREAM / TRACK: step of 15 deg applied without firmware profile
  add("STREAM_reply", Q(usb("STREAM", 3)));
  { size_t w = Wire.ev.size(); uint32_t t0 = g_ms; add("TRACK_15_reply", Q(usb("TRACK 15 0", 1))); for (int k = 0; k < 15; k++) { run(49); usb("TRACK 15 0", 1); }   /* refreshed at 20 Hz like the HTML bridge */
    dump_series(csv, "TRACK_15", w, t0);
    double first = 0, tf = 0; for (size_t i = w; i < Wire.ev.size(); i++) { auto& e = Wire.ev[i]; if (e.ch == 0 && e.addr == 0x40 && !e.fullOff) { double a = angle_of(0, e.count); if (std::fabs(a - 15) < 0.5) { tf = (e.ms - t0) / 1000.0; first = a; break; } } }
    add("TRACK_15_time_to_reach_s", std::to_string(tf)); add("TRACK_15_angle_at_that_write_deg", std::to_string(first));
    add("TRACK_15_equivalent_rate_deg_s_over_one_20ms_tick", std::to_string(15.0 / 0.020));
    add("TRACK_pwm_rewrite_period_ms", std::to_string((int)TS_MS)); }
  // --- TRACK keeps being rewritten at 50 Hz while the reference is constant
  { size_t w = Wire.ev.size(); for (int k = 0; k < 10; k++) { usb("TRACK 15 0", 1); run(49); } size_t n = pca_writes_since(w); add("TRACK_const_ref_500ms_pwm_writes_q1_q2", std::to_string(n)); }

  // --- limits / NaN / malformed
  add("TRACK_20_5_reply", Q(usb("TRACK 20.5 0"))); add("TRACK_neg21_reply", Q(usb("TRACK -21 0")));
  add("TRACK_nan_reply", Q(usb("TRACK nan 0"))); add("TRACK_inf_reply", Q(usb("TRACK inf 0")));
  add("TRACK_20_20_reply", Q(usb("TRACK 20 20")));
  add("TRACK_extra_token_reply_while_streaming", Q(usb("TRACK 1 2 x")));
  add("MOVE_while_streaming_reply", Q(usb("MOVE 1 1")));
  add("CIRCLE_while_streaming_reply", Q(usb("CIRCLE")));
  add("STREAM_again_reply", Q(usb("STREAM")));

  // --- timeout: 500 ms without TRACK
  usb("TRACK 5 5"); { size_t m = mark(Serial); run(400); bool stillStream = streaming; run(150); auto ev = since(Serial, m);
    std::string e; for (auto& x : ev) e += x + " | "; add("timeout_400ms_still_streaming", stillStream ? "true" : "false"); add("timeout_after_550ms_streaming", streaming ? "true" : "false"); add("timeout_serial_event", Q(e));
    size_t w = Wire.ev.size(); run(200); add("pwm_writes_during_hold_200ms", std::to_string(pca_writes_since(w))); add("held_q_deg", "[" + std::to_string(q[0]) + "," + std::to_string(q[1]) + "]");
    add("TRACK_after_timeout_reply", Q(usb("TRACK 1 1"))); }

  // --- STREAM refused while MOVE is running, STOP semantics
  usb("MOVE 18 0", 2); add("STREAM_while_moving_reply", Q(usb("STREAM"))); add("STOP_reply", Q(usb("STOP"))); run(50); add("moving_after_STOP", moving ? "true" : "false");

  // --- RS-485 restrictions (ASCII, addressed @1)
  add("rs485_STREAM", Q(rs("@1 STREAM"))); add("rs485_TRACK", Q(rs("@1 TRACK 1 1"))); add("rs485_STATUS", Q(rs("@1 STATUS")));
  add("rs485_wrong_node_STATUS", Q(rs("@2 STATUS"))); add("rs485_STOP", Q(rs("@1 STOP"))); add("rs485_MOVE_allowed", Q(rs("@1 MOVE 3 3"))); run(1500);
  add("rs485_MOVE_has_no_500ms_watchdog_note", Q("MOVE/CIRCLE are not supervised by TRACK_TIMEOUT_MS (code path: only `streaming` branch checks it)"));

  // --- STOP then STREAM with q != 0 starts from current q (no jump at entry)
  usb("STOP"); add("STREAM_entry_trackQ_equals_q", (trackQ[0] == q[0] && trackQ[1] == q[1]) ? "true" : "false");

  // --- OFF
  { size_t w = Wire.ev.size(); add("OFF_reply", Q(usb("OFF"))); bool allOffWritten = false; for (size_t i = w; i < Wire.ev.size(); i++) if (Wire.ev[i].reg == 0xFD && Wire.ev[i].val == 0x10) allOffWritten = true;
    add("OFF_writes_ALL_LED_OFF_H_0x10", allOffWritten ? "true" : "false"); add("armed_after_OFF", armed ? "true" : "false"); add("MOVE_after_OFF_reply", Q(usb("MOVE 1 1"))); }

  // --- parser robustness
  usb("ARM", 25); { std::string longLine(200, 'A'); add("overlong_line_reply", Q(usb(longLine, 5))); add("after_overlong_STATUS_ok", Q(usb("STATUS"))); }
  add("unknown_command_reply", Q(usb("FOO"))); add("empty_line_reply", Q(usb("", 3)));

  // --- I2C fault on second PCA during TRACK
  usb("STREAM"); Wire.failAddr = 0x41; usb("TRACK 2 2", 40); add("i2c_fault_healthy_after", healthy ? "true" : "false"); add("i2c_fault_armed_after", armed ? "true" : "false");
  { std::string s; for (size_t i = Serial.lines.size() > 3 ? Serial.lines.size() - 3 : 0; i < Serial.lines.size(); i++) s += Serial.lines[i].second + " | "; add("i2c_fault_last_serial_lines", Q(s)); }
  add("after_fault_MOVE_reply", Q(usb("MOVE 1 1"))); add("after_fault_STATUS_reply", Q(usb("STATUS")));

  fclose(csv);
  printf("{\n"); for (size_t i = 0; i < R.size(); i++) printf("  \"%s\": %s%s\n", R[i].first.c_str(), R[i].second.c_str(), i + 1 < R.size() ? "," : ""); printf("}\n");
  return 0;
}
