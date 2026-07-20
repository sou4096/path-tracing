# Luminous Loop

大学のコンピュータグラフィックス課題向けに制作した、未来的な3Dレーン上の固定譜面型弾幕回避ゲームです。通常時は640×360のHDRラスタライズ、Spaceで停止したフォトモードではOpenGL Compute ShaderによるGPUパストレーシングを使用します。

## 動作環境

- Windows 10/11（64 bit）
- Visual Studio 2022 17.14以降、C++デスクトップ開発
- OpenGL 4.3以上のGPU・ドライバー
- FreeGLUT 3.8.0、GLEW 2.3.1（`vcpkg.json`で固定）

開発時の実機テストは AMD Radeon RX 9070 XT / OpenGL 4.3 Core / GLSL 4.60 で実施しました。コードはIntel・AMD・NVIDIA固有拡張を使用していません。当初想定はIntel Arcでしたが、実機でFreeGLUTが選択したレンダラーはAMD GPUでした。

## セットアップとビルド

PowerShellでプロジェクトのルートから次を実行します。

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dependencies.ps1
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Configuration Debug -Rebuild
```

`-ExecutionPolicy Bypass` はこの2つの子プロセスにだけ適用され、PC全体の実行ポリシーは変更しません。

依存導入後は `パストレーシング.sln` をVisual Studioで開き、`x64 / Debug` または `x64 / Release` をビルドできます。実行ファイルは `bin\x64\Debug\LuminousLoop.exe` などに生成されます。GLSLはビルド後に実行ファイル横の `shaders` へ自動コピーされます。

日本語を含むパス上ではvcpkgのレジストリ展開が失敗する場合があるため、セットアップスクリプトはASCIIの一時パスで依存を構築し、完成した `x64-windows` ツリーだけをプロジェクトへ配置します。

短い自動検証は次のコマンドです。

```powershell
cd .\bin\x64\Debug
.\LuminousLoop.exe --smoke-test
# 画像も確認する場合（ラスタとフォトモードをBMP保存）
.\LuminousLoop.exe --smoke-test --capture-test
```

起動時には `GL_VENDOR`、`GL_RENDERER`、`GL_VERSION`、`GL_SHADING_LANGUAGE_VERSION` をコンソールへ表示します。OpenGL 4.3、Compute Shader、SSBO、浮動小数点テクスチャ、FBO、シェーダーの問題は詳細を標準エラーへ出します。

## 操作

| 入力 | 動作 |
|---|---|
| WASD / 矢印 | X-Z平面上で移動 |
| Shiftを押しながら移動 | 低速・精密移動 |
| Space | ゲームモード／フォトモード切替 |
| Esc | ポーズ／再開 |
| 右クリック | 実動作するFreeGLUTメニュー |
| R | ゲームオーバー時のリスタート |
| F12 | 現在の表示を `screenshots` にBMP保存 |
| I / J / K / L | フォトモードのカメラ前後左右移動 |
| U / O | フォトモードのカメラ上下移動 |
| C | フォトモードのカメラを初期位置へ戻す |

HP、スコア、周回数、速度倍率、FPS、弾数、強化弾数、モード、累積サンプル数はタイトルバーへ表示します。画面左上の発光バーはHPです。

## ゲーム設計

- 30秒を1周とする固定イベント譜面
- 直線レーン、隙間壁、左右交差、扇状、発射時自機狙い、複合最終区間の6パターン
- 周回ごとに `1 + loop * 0.08` の弾速倍率と `1 + loop * 0.05` の密度指標
- 最大2000発の固定配列を再利用し、フレームごとの `new/delete` は行わない
- 通常弾は1ダメージ、赤紫色の強化弾は2ダメージ
- 最大HP 3、被弾後0.8秒無敵、3周ごとに1回復
- ゲーム更新は固定60 Hz、描画は可変。1フレーム最大5更新でスパイラルを防止

## ラスタライズ

ゲームモードは640×360のRGBA16F FBOへ描画し、ウィンドウへアスペクト比を維持して拡大します。床・壁は自作の64×64手続きテクスチャをUV反復しており、外部画像・音源は使用していません。弾はポイントスプライトのインスタンシング、深度テスト、加算ブレンド、発光しきい値による軽量Bloom、Reinhardトーンマッピング、ガンマ補正を使います。

## パストレーシング

フォトモードへ入るとゲーム更新を止め、同一の `Game` / `BulletManager` データを `SphereGPU`（2個のvec4相当、32バイト）へ変換してSSBOへ送ります。計算量を安定させるため、カメラに近い弾を優先し最大256個を選びます。

実装内容：

- カメラレイとサブピクセルジッター
- 球体、有限床、左右壁、奥壁との交差判定
- 拡散反射、金属寄り反射、最大4バウンス、ロシアンルーレット
- 発光弾、固定面光源、強化弾1個を選ぶ直接光サンプリング
- シャドウレイによるソフト照明、間接照明、カラーブリーディング
- 2枚のRGBA32Fテクスチャを使う安全なピンポン累積
- HDR、Reinhardトーンマッピング、ガンマ補正
- カメラ移動時の累積リセット
- `glDispatchCompute` 後の画像・テクスチャメモリバリア

本格的な動的BVH、屈折、ガラス、MISは対象外です。弾数を256個に選別する方式は、大学課題の画質・理解しやすさ・実行時間のバランスを優先した判断です。

## 構成

- `Application`: OpenGL初期化、固定更新、入力、メニュー、モード切替
- `Game`: HP、スコア、周回、固定譜面、プレイヤー
- `BulletManager`: 2000発プール、移動、再利用、当たり判定
- `RasterRenderer`: HDR FBO、レーン、弾、発光、HP UI、表示
- `PathTracer`: SSBO変換、Compute実行、累積、自由カメラ
- `Shader`: ファイル読込、コンパイル・リンクログ
- `Texture`: 外部素材を使わない手続きテクスチャ

## 依存ライセンス

FreeGLUTとGLEWはvcpkgから取得し、バイナリやヘッダーをGitへ含めていません。正確なライセンス本文はセットアップ後の `vcpkg_installed\x64-windows\share\freeglut\copyright` および `share\glew\copyright` に配置されます。作品固有の画像・音源など外部アセットはありません。

AI利用の範囲と人間側で確認すべき設計判断は [AI_USAGE.md](AI_USAGE.md) に記録しています。
