# RERev Untouchable

Resident Evil Revelations(PC Steam)용 모드입니다. 적의 공격을 자동으로 회피하고, 체술을 쓸 수 있을 때 자동으로 체술을 쓰고, 버튼 연타를 대신하며, 내 캐릭터와 AI 파트너의 이동 속도를 높입니다. 게임 안 설정 창(F8)에서 바로 바꿀 수 있습니다.

[English](README.en.md)

## 필요한 것

- Resident Evil Revelations Steam PC판(현재 Steam 버전). 다른 버전에서는 모드가 스스로 꺼집니다.
- 게임 폴더의 32비트 ASI 로더. FusionFix를 쓰고 있다면 이미 있습니다. 없다면 [ASI 로더 설치](#asi-로더-설치)를 보세요.

## ASI 로더 설치

게임 폴더(`rerev.exe`가 있는 폴더)에 `winmm.dll`이 이미 있다면 건너뛰세요.

1. Ultimate ASI Loader 배포 페이지를 엽니다: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
2. 최신 릴리스에서 **`Ultimate-ASI-Loader.zip`**(32비트용, `_x64`가 붙지 않은 파일)을 내려받습니다.
3. 압축 파일 안의 `dinput8.dll`을 게임 폴더에 복사하고 이름을 **`winmm.dll`**로 바꿉니다. 게임 폴더의 `dinput8.dll`은 다른 모드(예: Partner Raid Mode)가 쓰는 경우가 있어 `winmm.dll` 이름을 권장합니다.

## 설치

1. 게임을 종료합니다.
2. Steam 라이브러리에서 Resident Evil Revelations를 오른쪽 클릭하고 **관리 → 로컬 파일 보기**를 눌러 게임 폴더를 엽니다.
3. 압축 파일 안의 `scripts` 폴더를 게임 폴더에 풀어 넣습니다. 폴더를 합칠지 물으면 **예**를 고릅니다. `scripts` 폴더에 `RERev.Untouchable.asi`와 `RERev.Untouchable.ini`가 들어가야 합니다.
4. 게임을 실행합니다.

업데이트할 때 기존 설정을 유지하려면 `scripts/RERev.Untouchable.asi`만 교체하세요. 새 옵션에는 기본값이 적용됩니다.

## 기능

- **자동 회피**: 적의 공격을 회피할 수 있는 순간에 자동으로 회피합니다. 항상, 지정한 키를 누르고 있을 때, 이동하는 동안 중에서 고릅니다.
- **자동 체술**: 체술을 쓸 수 있을 때 자동으로 체술을 씁니다. 차지(버튼을 길게 눌러 강하게 때리는) 체술도 고를 수 있으며, 차지 중 액션 버튼을 누르면 바로 때립니다.
- **자동 연타**로 넘어졌을 때 일어나거나 적에게서 벗어나는 데 필요한 버튼을 반복해서 누릅니다.
- **수영 속도**는 AI 파트너 설정과 관계없이 게임 전체에 적용됩니다.
- **이동 속도**: 달리기, 앞뒤 걷기, 평행 이동(옆으로 걷기), 평행 이동 중 회전 속도를 각각 0.5–3배로 바꿉니다. AI 파트너(캠페인 파트너, Raid 모드의 AI 파트너)에도 같은 배율을 적용할 수 있습니다.

모든 기능은 게임이 원래 허용하는 순간에만 동작합니다.

## 사용법

게임에서 **F8**을 누르면 설정 창이 열리고 닫힙니다. 마우스가 설정 창 위에 있는 동안에는 게임 조작이 멈춥니다. 바꾼 설정은 바로 적용되고 `RERev.Untouchable.ini`에 저장됩니다.

## 설정 파일

설정은 `scripts\RERev.Untouchable.ini`에 있습니다. 게임 중 INI를 직접 고쳐 저장해도 1초 안에 적용됩니다.

| 항목 | 기본값 | 설명 |
|---|---|---|
| `AutoDodge` | `1` | 자동 회피. `0` 끔, `1` 항상, `2` `DodgeKey`를 누르고 있을 때, `3` 이동하는 동안(L스틱이나 WASD·방향키) |
| `DodgeKey` | `CapsLock` | `AutoDodge=2`의 키: `CapsLock`, `Mouse4`, `Mouse5`, `Mouse3`, `LAlt`, `Z`, `X`, `C`, `V`, `B`, 게임패드(XInput) `PadLB`, `PadRB`, `PadLT`, `PadRT`, `PadL3`, `PadR3`, `PadA`, `PadB`, `PadX`, `PadY`, `PadBack`, `PadUp`, `PadDown`, `PadLeft`, `PadRight`. 패드 버튼은 원래 게임 동작도 함께 합니다. |
| `AutoTech` | `2` | 자동 체술. `0` 끔, `1` 켜기, `2` 켜기와 차지 체술 |
| `AutoMash` | `1` | 자동 연타. `0` 끔, `1` 켜기 |
| `RunSpeed` | `1.2` | 달리기 속도 배율(0.5–3). `1`은 원래 속도입니다. |
| `WalkSpeed` | `1.2` | 앞뒤로 걷는 속도 배율(0.5–3) |
| `StrafeSpeed` | `1.2` | 평행 이동(옆으로 걷기) 속도 배율(0.5–3) |
| `TurnSpeed` | `1.2` | 평행 이동 중 몸을 카메라 방향으로 돌리는 속도 배율(0.5–3) |
| `PartnerSpeed` | `1` | AI 파트너에도 위 속도 배율을 적용. `0` 끔, `1` 켜기 |
| `SwimSpeed` | `1.2` | 수영 속도 배율(0.5–3) |
| `Language` | `en` | 설정 창 언어(`en`, `ko`) |
| `PanelKey` | `F8` | 설정 창 키(`F1`–`F12`) |

## 알려진 제한 사항

- 온라인 Raid와 온라인 협동 플레이에서는 쓰지 않는 것을 권장합니다. 파트너 속도는 AI 파트너에만 적용됩니다.
- 자동 회피의 "이동하는 동안"은 기본 키 배치(WASD, 방향키)를 기준으로 합니다.
- 설정 창의 한국어 표시에는 Windows 글꼴 폴더의 맑은 고딕(또는 나눔고딕, 굴림)이 필요합니다.

## 제거

게임을 종료하고 `scripts` 폴더의 `RERev.Untouchable.asi`, `RERev.Untouchable.ini`, `RERev.Untouchable.log`를 삭제합니다.

## 문제 제보

제보는 이 모드의 Nexus Mods 페이지 **Bugs** 탭으로 받습니다.

1. 문제가 생길 때까지 플레이한 뒤 게임을 종료합니다.
2. 게임을 다시 켜기 전에 `scripts` 폴더의 다음 파일을 ZIP 하나로 묶어 Google Drive 같은 곳에 올리고, 공유 링크를 제보에 적습니다(로그는 게임을 켤 때마다 새로 쓰입니다).
   - `RERev.Untouchable.log`
   - `RERev.Untouchable.ini`
3. 무엇을 봤는지, 에피소드나 모드(캠페인, Raid), 함께 쓰는 다른 모드를 적어 주세요.

파일에는 게임과 모드 데이터(설정, 동작 기록)만 있고 개인 정보는 없습니다.

## 빌드

macOS 또는 Linux에서 Python 3과 MinGW-w64의 i686 컴파일러(`i686-w64-mingw32-gcc`, `i686-w64-mingw32-g++`)가 필요합니다. `vendor` 폴더에 Dear ImGui와 MinHook이 들어 있습니다.

```sh
./build.sh
```

결과물은 `dist/RERev.Untouchable.asi`입니다. 라이선스는 `LICENSE`와 `THIRD_PARTY_LICENSES.txt`를 참고하세요.
