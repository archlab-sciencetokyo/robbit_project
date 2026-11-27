# robbit-tang

**robbit-tang**はFPGAを活用する扱いやすいtwo-wheeled self-balancing robotである。

これは、**CFU Proving Ground**というオープンソースの開発環境と**Tang Nano 20K** FPGAボードを使用して開発されている。  

**CFU Proving Ground**の詳細は
[archlab-sciencetokyo/CFU-Proving-Ground（gowinブランチ）](https://github.com/archlab-sciencetokyo/CFU-Proving-Ground/tree/gowin)
を参照してほしい。

- 推奨OS: **Ubuntu Linux**.
- FPGA開発ツール: **Gowin EDA**（論文で使用した版: **v1.9.12.02**）。

以下の写真はrobbit-tangの写真である。

<table>
    <tr>
        <td><img src="setting/image/bcar-structure-front.JPG" alt="画像1" width="200"></td>
        <td><img src="setting/image/bcar-structure-side.JPG" alt="画像2" width="200"></td>
</table>

-----

## 構成部品

robbit-tangの組み立てには以下の部品を使用する。FPGAボード以外の価格は2025年8月時点の価格である。Tang Nano 20Kの購入先と価格は未記載である。

| 購入先 | 品名 | URL | 合計 | 数量 | 単価 |
|:---|:---|:---|:---|:---|:---|
| — | Sipeed Tang Nano 20K | — | — | 1 | — |
| Amazon | MPU-6050 3軸加速度計・ジャイロモジュール MPU-6050 | https://www.amazon.co.jp/gp/product/B0DL5D5V4B/ | 1949 | 6 | 325 |
| Amazon | タミヤ 楽しい工作シリーズ No.188 ミニモーター標準ギヤボックス 8速 70188 | https://www.amazon.co.jp/gp/product/B002R0DQCK/ | 632 | 1 | 632 |
| Amazon | タミヤ 楽しい工作シリーズ No.193 スリムタイヤセット (36・55mm径) 70193 | https://www.amazon.co.jp/gp/product/B003YORNNG/ | 528 | 1 | 528 |
| Amazon | タミヤ 楽しい工作シリーズ No.157 ユニバーサルプレート 2枚セット (70157) | https://www.amazon.co.jp/dp/B001VZHRXG/ | 660 | 4 | 165 |
| Amazon | TB6612FNGデュアルDCモータドライバモジュール | https://www.amazon.co.jp/dp/B0F2949HQR/ | 998 | 3 | 333 |
| Amazon | SpiインターフェースフルカラーTft Lcdディスプレイ | https://www.amazon.co.jp/dp/B0F2HLG88G/ | 1999 | 2 | 1000 |
| Amazon | EEMB 3.7V 充電式 リチウムイオン電池 653042 820mAh | https://www.amazon.co.jp/gp/product/B08D6B3PC4/ | 2499 | 4 | 625 |
| Amazon | TP4056 Type-C USB リチウム電池充電器モジュール | https://www.amazon.co.jp/dp/B0C8HNLM29/ | 525 | 3 | 175 |

## 開発方法

robbit-tangの開発は以下の手順を想定している。

1. robbit-tangの組み立て
2. プログラム書き込み(Bitstream、バイナリ生成、コンフィギュレーション)
3. 動作確認
4. パラメータチューニング

上記の手順でrobbit-tangの開発を行う際は、./setting/manualフォルダ内にある[**robbit-tang_manual.pdf**](./setting/manual/robbit-tang_manual.pdf)と
[**robbit-tang_system.pdf**](./setting/manual/robbit-tang_system.pdf)を参考にする。

まずは、**robbit-tang_manual.pdf**に記載されている手順に沿ってrobbit-tangの組み立てと動作確認を行うと良い。

動作確認まで終えることができたら、**robbit-tang_system.pdf**も参考にしながら、パラメータチューニングに取り組むことをお勧めする。

- [robbit-tang_manual.pdf](./setting/manual/robbit-tang_manual.pdf) : robbit-tangの組み立て手順と開発手順が示されている
- [robbit-tang_system.pdf](./setting/manual/robbit-tang_system.pdf) : robbit-tangに実装されている制御手法が示されている

### プログラムの生成と書き込み

robbit-tangフォルダで以下を実行する。

```bash
make init
```

次に、robbit-tang/CFU-Proving-Groundフォルダで以下を実行する。
Gowin EDAとRISC-Vツールチェーンのパスは、使用環境に合わせて設定する。
```bash
make prog
make bit
make conf
```

生成されるBitstreamファイルは`CFU-Proving-Ground/build/main.fs`である。
`bitstream/main.bit`はrobbit-tang用ではないため、使用しない。
初期化後に`setting/new_files`を変更した場合は、robbit-tangフォルダで`make init`または`make update`を実行すると反映される。
`setting/patches`を変更した場合や適用済みパッチ部分を直接編集した場合は、更新処理が停止する。
必要な変更を保存してから、robbit-tangフォルダで`make reset`、`make init`の順に実行する。
`make reset`はサブモジュール内の追跡対象ファイルへの変更と生成物を破棄するため、編集内容は先に保存しておく。

### ボタン操作

ボタン入力は20 msのチャタリング除去後、最初の押下確定から50 ms以内に両ボタンが押された状態になれば、同時押しとして判定する。
両押しにならなければ、受付時間終了時に最初のボタンの単独押しを確定する。
イベントはソフトウェアがクリアするまで保持し、両ボタンを離してから次の押下を受け付ける。長押しでも操作は1回となる。
受付時間は`setting/new_files/robbit.v`の`BUTTON_CHORD_WINDOW_MS`で変更できる。

## メモリーマップ

| addr   |  description                     |
| -----------| -----------------------------|
| 0x00000000 - 0x00003FFF | 16KiB Instruction Memory     |
| 0x10000000 - 0x10003FFF | 16KiB Data Memory            |
| 0x20000000 - 0x2000FFFF | 65,536 pixels × 3 bits Video Memory (24KiB) |
| 0x30000000 | IMU Acceleration Y, X |
| 0x30000004 | IMU Angular Velocity X, Acceleration Z |
| 0x30000008 | IMU Angular Velocity Z, Y |
| 0x30000010 | 100KHz Timer Clock |
| 0x30000040 | Motor Control with PWM |
| 0x30000044 | Latched Button Press Events |
| 0x30000048 | Button Event Clear (write-one-to-clear) |
| 0x40000000 | performance counter control (0: reset, 1: start, 2: stop)|
| 0x40000004 | mcycle                  |
| 0x40000008 | mcycleh                 |
| 0x80000000 | tohost (for simulation) |

## バージョン履歴

### version 1.0

- 2025/10/31: version 1.0 公開
