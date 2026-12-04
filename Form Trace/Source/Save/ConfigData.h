#pragma once

// ゲーム設定データ
struct ConfigData
{
    // 設定データのバージョン
    int version = 1;

    // オーディオ設定（0～100）
    int bgmVolume = 100;
    int seVolume = 100;

    // 今後追加する設定の例
    // bool fullscreen = false;
    // int resolution = 0;
    // int graphicsQuality = 1;
};
