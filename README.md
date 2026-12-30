# 보리의 항해 1.0 알파 · Ocean Adventure Game

[**Windows 64비트 실행판 다운로드**](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v1.0.0/downloads/Bori-1.0-Alpha-Windows-x64.zip) · [1.0 Unity 프로젝트](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v1.0.0/downloads/Bori-Unity-1.0.zip)

실행판 ZIP의 압축을 모두 풀고 폴더 안의 `Bori.exe`를 실행하세요. Unity를 설치할 필요는 없습니다.

이전 버전 · [0.9 Unity 프로젝트](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.9.0/downloads/Bori-Unity-0.9.zip) · [0.9 HTML 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.9.0/downloads/Bori-Play-0.9.zip) · [0.8 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.8.0/downloads/Bori-Play-0.8.zip) · [0.7 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.7.0/downloads/Bori-Play-0.7.zip)

귀여운 선원들이 한 배를 타고 사실적인 바다를 누비는 3D 항해 모험 게임입니다. 2~6인 협동으로 식량을 구하고, 해적선과 해양 괴물에 맞서며, 세계의 비밀을 찾는 것이 목표입니다.

**1.0 알파는 Unity 6로 만든 1인용 게임입니다.** V로 1인칭과 3인칭을 전환합니다. 선미의 높은 갑판에는 조타륜 양옆의 계단으로 올라갑니다. 낮은 선수 턱은 직접 뛰어넘을 수 있습니다. Z로 검을 들고 클릭하거나 J를 누르면 가로 베기, 되받아 베기, 올려 베기가 이어집니다. X로 꺼낸 권총은 발사 직후 총구가 들렸다가 내려오며 재장전합니다. Esc로 일시정지하고 F11로 전체 화면을 전환할 수 있습니다.

함포를 쏘면 포신과 수레가 함께 밀리고, 보리도 손잡이를 잡은 채 뒤로 물러납니다. 배는 파도의 높이와 기울기를 조금 늦게 따라갑니다. 비스듬히 부딪히면 옆으로 미끄러지며 속도가 줄어듭니다.

보리는 뱃전에서 뛰어내려 헤엄칠 수 있습니다. 배에 가까이 가면 구조줄이 내려옵니다. E를 누르거나 줄을 향해 계속 헤엄치면 줄을 잡고 갑판으로 올라갑니다. 돛을 접으면 천과 줄이 가로막대인 활대 아래로 함께 모입니다.

첫 항해에서 보리는 은빛고기를 낚고 비늘에 숨은 단서를 따라 물비늘 석문을 찾습니다. 종소리를 세 번 들으면 선창에서 보냉고를 설치해 식량을 여섯 끼까지 보관할 수 있습니다.

한 명이 앞돛과 큰돛을 따로 돌리고, 바람을 읽으며 조타와 정박, 포격을 할 수 있습니다. 피격되면 선창에 물이 차오릅니다. 사다리로 내려가 구멍을 막고 펌프로 물을 빼면 배가 다시 떠오릅니다. 가로세로 100km의 시험 해역에는 섬과 암초가 반복 배치됩니다.

[Unity 6 프로젝트](Unity/)와 [HTML 비교판](tools/viewer/)은 [항해·전투 코드](Source/OceanAdventure/)와 0.5에서 복원한 보리와 범선, 섬의 모델을 공유합니다. Unity 프로젝트 ZIP에는 Windows와 Linux 64비트용 항해 모듈과 해역 자료가 들어 있습니다. Git 소스에서는 [자료 준비 코드](tools/unity/build.py)로 생성합니다. [기존 언리얼 프로젝트](OceanAdventure.uproject)도 남아 있습니다.

Unity 6000.0.62f1로 Windows용 게임을 빌드했습니다. Linux에서 Windows 프로그램을 구동하는 Wine으로 압축본의 `Bori.exe`를 실행해 조작을 확인했습니다. 실제 Windows PC의 성능과 음향은 미확인입니다. [엔진 비교 결과](docs/engines.md)에서 검증 범위를 확인할 수 있습니다. 온라인 협동은 개발 예정입니다.

[게임 기획](docs/game-design.md) · [스토리](docs/story.md) · [개발 로드맵](docs/roadmap.md) · [에셋 출처](assets/README.md) · [테스트](tests/README.md)
