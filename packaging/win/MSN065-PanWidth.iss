; MSN065 Pan and Width — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=<ver> packaging\win\MSN065-PanWidth.iss
; AppId は製品ごとに固定。更新で変えない
#define MyAppName "MSN065 Pan and Width"
#define BaseName "MSN065-PanWidth"
#define Target "PanWidthLab"
#define AppGuid "{{A589FA95-5B95-4308-BD6C-313B474588E9}"
#define SupportURL "https://github.com/kazufumi01/PanWidthLab/issues"
#include "common.iss"
