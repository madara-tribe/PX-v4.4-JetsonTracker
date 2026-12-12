// 計測 CSV の見出しと 1 行の書き方が、整理する前の px2（inference.cpp
// の直書き）と同じことを確かめる。 px-mujoco の realdata.py、bench/summarize.py、docs/data/real/
// の記録がこの形を前提にしている。
#include <cstdio>
#include <sstream>
#include <string>

#include "io/timing_csv.hpp"

namespace {

// 整理する前の見出し（inference.cpp 106〜111 行をそのまま写した）
const char* kOldHeader =
    "time_s,frame_id,provider,fp16,first_frame,capture_ms,pre_ms,infer_ms,post_ms,"
    "control_ms,loop_ms,n_det,best_conf,box_area,"
    "detected,yaw_err_deg,pitch_err_deg,cmd_x_deg,cmd_y_deg,published,"
    "session_id,to_watch,frame_age_ms,"
    "servo_at_capture_x_deg,servo_at_capture_y_deg,"
    "target_abs_x_deg,target_abs_y_deg,pred_off_x_deg,pred_off_y_deg";

// 整理する前の 1 行の書き方（inference.cpp 606〜622 行と同じ式）
std::string oldRow(const io::FrameRecord& r) {
  std::ostringstream o;
  o << r.time_s << ',' << r.frame_id << ',' << r.provider << ',' << (r.fp16 ? 1 : 0) << ','
    << (r.first_frame ? 1 : 0) << ',' << r.capture_ms << ',' << r.pre_ms << ',' << r.infer_ms << ','
    << r.post_ms << ',' << r.control_ms << ',' << r.loop_ms << ',' << r.n_det << ',' << r.best_conf
    << ',' << r.box_area << ',' << (r.detected ? 1 : 0) << ',' << r.yaw_err_deg << ','
    << r.pitch_err_deg << ',' << r.cmd_x_deg << ',' << r.cmd_y_deg << ',' << (r.published ? 1 : 0)
    << ',' << r.session_id << ',' << (r.to_watch ? 1 : 0) << ',' << r.frame_age_ms << ','
    << r.servo_at_capture_x_deg << ',' << r.servo_at_capture_y_deg << ',';
  if (r.detected) {
    o << *r.target_abs_x_deg << ',' << *r.target_abs_y_deg;
  } else {
    o << ',';
  }
  o << ',' << r.pred_off_x_deg << ',' << r.pred_off_y_deg;
  return o.str();
}

std::string newRow(const io::FrameRecord& r) {
  std::ostringstream o;
  for (size_t i = 0; i < io::kColumns.size(); ++i) {
    if (i)
      o << ',';
    io::kColumns[i].write(o, r);
  }
  return o.str();
}

io::FrameRecord sample(bool detected) {
  io::FrameRecord r;
  r.time_s = 12.3456789;
  r.frame_id = 345;
  r.provider = "trt";
  r.fp16 = true;
  r.first_frame = false;
  r.capture_ms = 25.123456;
  r.pre_ms = 3.71;
  r.infer_ms = 6.62;
  r.post_ms = 0.0213;
  r.control_ms = 0.15;
  r.loop_ms = 32.1288;
  r.n_det = 2;
  r.best_conf = 0.8734567f;
  r.box_area = 123456.75;
  r.detected = detected;
  r.yaw_err_deg = detected ? -1.23456789 : 0.0;
  r.pitch_err_deg = detected ? 7.7441612 : 0.0;
  r.cmd_x_deg = 91.111667;
  r.cmd_y_deg = 91.16162;
  r.published = detected;
  r.session_id = 3;
  r.to_watch = false;
  r.frame_age_ms = 12.5;
  r.servo_at_capture_x_deg = 91.0;
  r.servo_at_capture_y_deg = 90.0;
  if (detected) {
    r.target_abs_x_deg = r.servo_at_capture_x_deg + r.yaw_err_deg;
    r.target_abs_y_deg = r.servo_at_capture_y_deg + r.pitch_err_deg;
  }
  r.pred_off_x_deg = detected ? 0.4321 : 0.0;
  r.pred_off_y_deg = 0.0;
  return r;
}

} // namespace

int main() {
  std::string header;
  for (size_t i = 0; i < io::kColumns.size(); ++i)
    header += (i ? "," : "") + std::string(io::kColumns[i].name);
  int failed = 0;
  if (header != kOldHeader) {
    std::printf("FAIL header\n  old: %s\n  new: %s\n", kOldHeader, header.c_str());
    ++failed;
  }
  for (bool det : {true, false}) {
    const io::FrameRecord r = sample(det);
    if (oldRow(r) != newRow(r)) {
      std::printf("FAIL row (detected=%d)\n  old: %s\n  new: %s\n", det, oldRow(r).c_str(),
                  newRow(r).c_str());
      ++failed;
    }
  }
  if (failed == 0)
    std::printf("OK   header and rows match the previous format (%zu columns)\n",
                io::kColumns.size());
  return failed == 0 ? 0 : 1;
}
