# robbit_project(Two-wheeled self-balancing robot project)

**robbit_project**は、マイコンまたはFPGAを活用する扱いやすいtwo-wheeled self-balancing robot(TW-SBR)を作成するプロジェクトである。
TW-SBRは2輪のタイヤを制御し、車体を傾かせることで自立を可能にするロボットである。
FPGAを活用するTW-SBRは**robbit**、マイコンを活用するTW-SBRは**robbit-esp**と呼ばれる。
FPGA版には、Cmod A7-35Tを使用する**robbit-cmod**と、Tang Nano 20Kを使用する**robbit-tang**がある。

## 1. robbit

**robbit**はFPGAを活用する扱いやすいtwo-wheeled self-balancing robot(TW-SBR)である。
**robbit**はFPGAを用いるロボットの普及とFPGAの教育と研究に貢献することを目指している。
安価な市販部品を用いることでハードウェア費用を削減し，FPGA開発のフレームワークを活用することで技術的にも開発しやすくしている．

### 1.1. robbitの構成

下の写真が**robbit**の写真を示している。
車体上部には、FPGAボード、センサ、ディスプレイ、モータドライバなどが備え付けられている。
車体下部には、動力を提供するバッテリーやギアモータやタイヤなどが接続されている。

<table>
    <tr>
        <td><img src="./robbit-cmod/setting/image/bcar-structure-front.JPG" alt="画像1" width="200"></td>
        <td><img src="./robbit-cmod/setting/image/bcar-structure-side.JPG" alt="画像2" width="200"></td>
</table>

FPGAに実装するモジュールはすべてVerilog HDLで実装されている。
**robbit**の動作制御はPID制御で行っており、これはソフトウェアで実装されている。
ソフトウェアはRISC-Vプロセッサで動作する。
このため、開発者は**robbit**の開発を通じて、ロボットの組み立てやRTL設計を通したハードウェア開発だけでなく、PID制御による動作改善を通したソフトウェア開発も学ぶことができる

### 1.2. 特徴

**robbit**は[CFU Proving Ground](https://github.com/archlab-sciencetokyo/CFU-Proving-Ground)と呼ばれるオープンソースを利用することで、開発しやすいロボットになっている。
**robbit**の組み立て費用も2万円弱になっているので、既存のFPGAを利用するSelf-balancing robotの開発キットよりも安価になっている。
また、FPGAボードを取り外しできるようになっているので、複数人で作る際は、FPGAボードを共有して開発するとさらに費用を抑えることができる。

### 1.3. robbitの活用方法

**robbit**はPIDソフトウェアやハードウェアを変更することで、その動きが大きく変わる。
複数人で開発するときは、自立時間を競うコンテストなどを開いてみると面白いかもしれない。
自立時間を競う上で、風を追加したり、滑りやすい床で自立させたりするとさらに面白くなる。 

###  1.4. robbit プロジェクト構造

**robbit-cmod**の開発を行う場合は[robbit-cmodフォルダ](./robbit-cmod/)内を参照してほしい。
また、robbit-cmodフォルダ内には、[開発マニュアル](./robbit-cmod/setting/manual/robbit-cmod_manual.pdf)や
[システムマニュアル](./robbit-cmod/setting/manual/robbit-cmod_system.pdf)があるので、そちらを参考にして開発を進めてほしい。
さらなる詳細は、robbit-cmodフォルダ内のREADMEを参照してほしい。
Tang Nano 20K版の開発については、[robbit-tangフォルダ](./robbit-tang/)内の[README](./robbit-tang/README_ja.md)を参照してほしい。

    .
    └── robbit_project/
        ├── robbit-cmod/   <----------------- Cmod A7-35T版
        │   ├── CFU-Proving-Ground/
        │   └── setting/
        │       ├── image
        │       ├── manual
        │       └── new_files
        └── robbit-tang/   <----------------- Tang Nano 20K版
            ├── CFU-Proving-Ground/
            └── setting/
               ├── image
                ├── manual
                └── new_files


## 2. robbit-esp

**robbit**とは別に、**robbit-esp**と呼ばれる、ESP32-C3で制御するロボットも開発できる。
下の画像は**robbit-esp**の完成写真である。
**robbit-esp**の構成は、できるだけ**robbit**と同じ仕様にしている。
**robbit-esp**はBLE通信によるリアルタイムのパラメータ通信を可能にしているため、ディスプレイを接続していない。
**robbit-esp**を開発することで、マイコン開発を学べるだけでなく、**robbit**との動作比較も行える。

<table>
    <tr>
        <td><img src="./robbit-esp/image/esp32c3_front.jpg" alt="画像1" width="200"></td>
        <td><img src="./robbit-esp/image/esp32c3-structure-side.jpg" alt="画像2" width="200"></td>
</table>

### 2.1. robbit-esp プロジェクト構造
**robbit-esp**の開発を行う場合は[robbit-espフォルダ](./robbit-esp/)内を参照してほしい。
robbit-espフォルダ内には[開発マニュアル](./robbit-esp/manual/robbit-esp_manual.pdf)と
[システムマニュアル](./robbit-esp/manual/robbit-esp_system_manual.pdf)が存在するので、これらを参考に開発を進めてほしい。
さらなる詳細は、robbit-espフォルダ内のREADMEを参照してほしい。

    .
    └── robbit_project/
        └── robbit-esp/  <----------------- 参照フォルダ
            ├── image
            └── manual


## ライセンスに注意が必要なライブラリ

- Fusion / Madgwick algorithm
  - 入手元: <https://github.com/xioTechnologies/Fusion>
  - ライセンス: MIT License
  - 用途:
    - `robbit-cmod/setting/new_files/Madgwick/` と
      `robbit-tang/setting/new_files/Madgwick/` に，robbit が使用する最小構成の
      roll-only AHRS ラッパーを含めている。
    - `robbit-esp/robbit-esp.ino` に，対応する最小構成の roll-only AHRS
      実装を直接含めている。
  - どちらも Fusion をもとにした実装である。ライセンス表記はトップ階層の
    [LICENSE](./LICENSE) と
    [robbit-cmod/setting/new_files/Madgwick/License.md](./robbit-cmod/setting/new_files/Madgwick/License.md) と
    [robbit-tang/setting/new_files/Madgwick/License.md](./robbit-tang/setting/new_files/Madgwick/License.md)
    に含めている。

- avinabmalla / ESP32_BleSerial
  - 入手元: <https://github.com/avinabmalla/ESP32_BleSerial>
  - ライセンス: MIT License
  - 用途: `robbit-esp/robbit-esp.ino` で ESP32-C3 の BLE Serial 通信に使用する。
  - 備考: Arduino IDE で導入しやすいように，既存の ESP32_BleSerial ソースコードに
    Arduino-ESP32 環境向けの小さな互換性修正を加えた ZIP を
    [robbit-esp/ESP32_BleSerial_fixed.zip](./robbit-esp/ESP32_BleSerial_fixed.zip)
    に保存している。第三者 MIT ライセンス表記はトップ階層の
    [LICENSE](./LICENSE) にまとめている。

- ElectronicCats / mpu6050
  - 入手元: <https://github.com/ElectronicCats/mpu6050.git>
  - ライセンス: MIT License
  - 用途: `robbit-esp/robbit-esp.ino` で MPU-6050のインタフェースとして使用する。
  - ライセンス表記はトップ階層の [LICENSE](./LICENSE) にまとめている。

## 更新履歴

### 2025/10/31

- robbit_project(Two-wheeled self-balancing robot project)のversion 1.0を公開
