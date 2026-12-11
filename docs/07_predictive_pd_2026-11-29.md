# 07. 予測つき PD の追加（2026-11-29）

px-mujoco の `pxrl/baselines.py` の `PredictivePD` を、px2 に移した。**既定は無効**（`PREDICT=false`）で、無効のときは今までと同じ動き。

## 何を足したか

| 場所 | 中身 |
| --- | --- |
| `src/px2/include/control/predictive_pd.hpp`（新規） | 等速度のカルマンフィルタ（軸ごと）と、先読みの補正を出す `PredictivePd`。ROS にも OpenCV にも依存しない |
| `src/px2/src/inference.cpp` | パラメータ 6 個の宣言、DETECT に入るときの初期化、検出したフレームで補正を誤差に足してから PD へ、検出しないフレームで `onMiss`、CSV に 2 列 |
| `src/px2/include/inference.h` | メンバ `predict_enable_`、`predictor_` |
| `src/px3_launch/launch/px3_system_launch.py` | launch 引数 6 個（`predict_*`） |
| `launch_px.sh` | `PREDICT`、`PREDICT_LEAD_S`。`PREDICT=true` で `SERVO_LAG_MS` が未指定なら 167（2026-12-01 に 87 から変更） |
| `src/px2/tests/`（新規） | Python との一致テスト（`predictive_pd_parity.cpp`、正解データ 3 つ、作り直しの `gen_predictive_pd_golden.py`） |
| `src/px2/CMakeLists.txt` | `BUILD_TESTING` のときだけ一致テストをビルドして登録 |

## 動き（検出したフレーム）

1. `servo_at_capture`（撮影時の指令角。`servo_lag_ms` だけ前にずらして履歴から引く）+ 誤差 = 人の絶対角
2. 絶対角を軸ごとのカルマンフィルタに入れ、3 フレーム以上たまったら、推定した速度 × `predict_lead_s` を補正にする（±`predict_max_offset_deg` で制限）
3. 誤差 + 補正を、死帯の判定、D 項、増分のすべてに使う（シミュレーションの `err_offset` と同じ）
4. 検出できない時間が `predict_reset_after_s`（0.3 秒）を超えたら初期化。DETECT に入るたびにも初期化

## パラメータ（launch / `launch_px.sh`）

| パラメータ | 既定 | 意味 |
| --- | --- | --- |
| `predict_enable` | `false` | 有効にするか |
| `predict_lead_s` | `0.1` | 先読みの時間（秒）。シミュレーション（Optuna）の結果: 遅れ 60〜80 ms で 0.10、120 ms で 0.133、160 ms で 0.22 |
| `predict_accel_sigma` | `150.0` | 人の加速度のばらつき（°/s²）。フィルタの雑音 |
| `predict_meas_sigma` | `0.6` | 誤差の測定のばらつき（°） |
| `predict_max_offset_deg` | `10.0` | 補正の上限（°） |
| `predict_reset_after_s` | `0.3` | この時間、検出が無ければフィルタを初期化 |

Kp / Kd / 死帯は、遅れ 60〜80 ms では今の値（0.3 / 0.3 / 1.0）のままで最良だった。120 ms 以上では Optuna が Kp を下げた（120 ms: Kp 0.22、160 ms: Kp 0.14、Kd 0.19）。実機の遅れを測ってから決める。

## 確認したこと

- 一致テスト: Python の出力との差は最大 3.8e-14（3 ケース、各 600 周期。見失いによる初期化、補正の上限、片軸だけ有効を含む）
- `ci_checks/check_px_parameter_contract.py` が通る（launch と C++ の宣言が一致）
- clang-format 14.0.6、ruff が通る

## まだ確かめていないこと

- **Jetson での colcon ビルドと実機の動作。** この環境には ROS 2、ONNX Runtime、TensorRT が無く、`inference.cpp` 全体はコンパイルしていない（ヘッダ単体と一致テストだけコンパイルした）。最初に Jetson で `./build_px.sh` が通ることを確かめる
- シミュレーションの結果（S2・S3 で今の PD より小さいずれ）が、実機でも出るか。シミュレーションは実機で照合していない
- `servo_lag_ms` と `predict_lead_s` の実機での値

## 2026-12-01 の追記

- 実機は 30 fps（ループ 31 Hz）になり、Kp の既定を 0.15 にした（0.3 では左右に揺れた）。Kd 0.3、死帯 1.0 はそのまま
- 実測の遅れ: STEP の遅れ合計 約 200 ms（シミュレーションは camera.latency_ms 140 で 210 ms）。上の表では 160 ms の行（lead 0.22、Kp 0.14）が近い
- `SERVO_LAG_MS` の既定（`PREDICT=true` のとき）を 87 → 167 にした（カメラの遅れ 60 → 140 に置き換え）
- `PREDICT=true` を実機で試すのは、px-mujoco で遅れ 140 ms の Optuna をやり直し、`PREDICT_LEAD_S` を決めてから

## 2026-12-11 の実機の確認（PX4.4 の既定にした）

同じ日に、同じ線（2.0 m）と台の向きで、PD だけと予測つき PD を撮った。横の目標は主点。

| 設定 | S1 指令の変化 | 立っている 12 秒の指令の変化（横 / 縦） | S2 横の誤差 | S3 横の誤差 |
| --- | --- | --- | --- | --- |
| PD だけ | 2.8 回/秒 | 0 / 5 回 | 4.27° | 3.15° |
| 予測つき、先読み 0.18 秒、縦にも先読み | 6.9 回/秒 | 25 / 61 回 | 1.74° | 1.52° |
| 予測つき、先読み 0.12 秒、縦にも先読み | 6.5 回/秒 | 1 / 56 回 | 2.06° | 1.90° |
| **予測つき、先読み 0.12 秒、横だけ（既定）** | **4.4 回/秒** | **0 / 19 回** | **2.18°** | **1.51°** |

- 0.18 秒（シミュレーションの調整値）は、止まった人の前で横の指令が ±2° ほど揺れた。枠の細かい揺れを速度と見なすため。0.12 秒で消えた
- 縦の先読みは、枠の上下の揺れ（呼吸、枠の高さの揺れ）で縦の指令を揺らした。S1〜S3 は横に動く場面なので、縦は先読みしない（`PREDICT_PITCH=false`、px2 のパラメータ `predict_pitch`）
- 既定: `PREDICT=true`、`PREDICT_LEAD_S=0.12`、`PREDICT_PITCH=false`、`KD=0.10`、`DEAD_ZONE=1.2`、`SERVO_LAG_MS=167`。`PREDICT=false` で PD だけ（`KD=0.3`、`DEAD_ZONE=1.0`）に戻る
- 合格の目安（S2・S3 の誤差が PD より小さい、S1 の指令の変化が PD の 2 倍以内、見失い 0）をすべて満たした

