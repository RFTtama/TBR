# TBR (TB++)

昔作ったコンソールゲームのリファクタリング中。言語は生C。

## ビルド

### Visual Studio
`TB++.sln` を開いてビルドする。

### CMake
```sh
cmake -S . -B build
cmake --build build
```

Windows依存（windows.h、MSVCの `_s` 系関数など）はプラットフォーム層への分離を進めている途中（#14）で、現時点ではWindowsでのビルドを前提とする。

## 構成
- `TB++/TB.c` — main
- `TB++/Data.c` / `Class.c` / `TBAI.c` / `Config.c` / `shop.c` — 旧クラスの構造体＋関数
- `TB++/TBfunc.c` — ゲーム進行まわりの関数
- `TB++/MT.c` — Mersenne Twister（ライセンスは MT.h 参照）
