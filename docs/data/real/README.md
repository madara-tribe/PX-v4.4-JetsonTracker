# 実機の記録(生の CSV)

px2 の `TIMING_CSV` で書いた、1 フレーム 1 行の記録。列の意味は `docs/03_commands.md` の「計測」、集計は `SeamlessTrack/bench/summarize.py`。
結果の数字は `docs/02_experiment_data.md` の「実機の追従」にまとめてある。座標と符号の決まりは `docs/CONVENTIONS.md`。

共通の条件: Jetson Orin Nano、TensorRT FP16(`PROVIDER=trt`)、30 fps(ループ 31 Hz)、`CAP_BUFFER=2`、人まで 2.0 m の線の上。

## ファイル名の決まり

`<設定>_<場面>_<回>.csv`。場面は `s1`(静止)、`s2`(普通の歩行)、`s3`(ゆっくり歩行)、`step`(止まった人へ向きを変える)。回は `a`、`b`、`c`。

## 2026-12-11(PD と予測つき PD を同じ日に比べた)

横の目標は主点(`YAW_TARGET=principal`)。台は線に対して約 10° 回っていた。

| 設定(接頭辞) | 今のコードで同じ設定にする起動のしかた | Kp / Kd / 死帯 | 先読み | ファイル |
| --- | --- | --- | --- | --- |
| `live` = PD | `PREDICT=false` | 0.15 / 0.3 / 1.0° | なし | `live_s1_a`、`live_s2_a〜c`、`live_s3_a〜c` |
| `pred` = 予測つき PD(シミュレーションの調整値) | `PREDICT=true PREDICT_LEAD_S=0.18 PREDICT_PITCH=true KD=0.10 DEAD_ZONE=1.2` | 0.15 / 0.10 / 1.2° | 0.18 秒、横と縦 | `pred_s1_a`、`pred_s2_a〜c`、`pred_s3_a〜c` |
| `pred12` = 予測つき PD(先読みを短く) | `PREDICT=true PREDICT_LEAD_S=0.12 PREDICT_PITCH=true KD=0.10 DEAD_ZONE=1.2` | 0.15 / 0.10 / 1.2° | 0.12 秒、横と縦 | `pred12_s1_a`、`pred12_s2_a`、`pred12_s3_a` |
| `fin` = **予測つき PD(PX4.4 の既定)** | 何も付けない | 0.15 / 0.10 / 1.2° | 0.12 秒、横だけ | `fin_s1_a`、`fin_s2_a`、`fin_s3_a` |

- どの設定かは、CSV の `pred_off_x_deg` / `pred_off_y_deg`(誤差に足した先読みの補正)でも確かめられる。`live` は両方 0、`fin` は縦が 0
- `pred` と `pred12` を撮ったときは `PREDICT_PITCH` がまだ無く、先読みは横と縦の両方に入っていた。今のコードで再現するには `PREDICT_PITCH=true` を付ける
- `SERVO_LAG_MS` は、予測つき PD のときは 167 ms、PD のときは 0(既定)

## 2026-12-01(30 fps に合わせたあとの PD)

横の目標は**画像の中心**(このときの px2 には主点の設定がまだ無かった)。台は線に対して約 24° 回っていた(線の正面 = 指令角 約 114°)。

| ファイル | 中身 |
| --- | --- |
| `live_s1_a〜c` | PD(Kp 0.15、Kd 0.3、死帯 1.0°)の S1 |
| `live_s2_a〜c`、`live_s3_a〜c` | 同じ PD の S2、S3(歩く速さは S2 0.74 m/s、S3 0.52 m/s) |
| `live_step_a〜c` | STEP。正面 2.0 m、横 1.0 m に立ち、カメラが向くまで。遅れ(約 190〜200 ms)を求めるのに使った |
| `fps_buf2.csv`、`fps30_check.csv` | 30 fps が出るかの短い確認(15 fps の原因を調べたときのもの。追従の評価には使わない) |
