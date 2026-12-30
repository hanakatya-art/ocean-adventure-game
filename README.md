# Ocean Adventure Game · 보리의 항해 0.9

[0.9 Unity 프로젝트](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.9.0/downloads/Bori-Unity-0.9.zip) · [0.9 HTML 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.9.0/downloads/Bori-Play-0.9.zip) · [0.8 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.8.0/downloads/Bori-Play-0.8.zip) · [0.7 플레이 ZIP](https://github.com/hanakatya-art/ocean-adventure-game/blob/downloads/v0.7.0/downloads/Bori-Play-0.7.zip)

귀여운 선원들이 한 배를 타고 사실적인 바다를 누비는 3D 항해 모험 게임입니다. 2~6인 협동으로 식량을 구하고, 해적선과 해양 괴물에 맞서며, 세계의 비밀을 찾는 것이 목표입니다.

이번 버전에서는 보리가 뱃전에서 뛰어내려 헤엄칠 수 있습니다. 배에 가까이 가면 구조줄이 내려옵니다. E를 누르거나 줄을 향해 계속 헤엄치면 줄을 잡고 갑판으로 올라갑니다. 돛을 접으면 천과 줄이 가로막대인 활대 아래로 함께 모입니다.

첫 항해에서 보리는 은빛고기를 낚고 비늘에 숨은 단서를 따라 물비늘 석문을 찾습니다. 종소리를 세 번 들으면 선창에서 보냉고를 설치해 식량을 여섯 끼까지 보관할 수 있습니다.

한 명이 앞돛과 큰돛을 따로 돌리고, 바람을 읽으며 조타와 정박, 포격을 할 수 있습니다. 피격되면 선창에 물이 차오릅니다. 사다리로 내려가 구멍을 막고 펌프로 물을 빼면 배가 다시 떠오릅니다. 가로세로 100km의 시험 해역에는 섬과 암초가 반복 배치됩니다.

[Unity 6 프로젝트](Unity/)와 [HTML 비교판](tools/viewer/)은 [항해·전투 코드](Source/OceanAdventure/)와 0.5에서 복원한 보리와 범선, 섬의 모델을 공유합니다. Unity 프로젝트 ZIP에는 Windows와 Linux 64비트용 항해 모듈과 해역 자료가 들어 있습니다. Git 소스에서는 [자료 준비 코드](tools/unity/build.py)로 생성합니다. [기존 언리얼 프로젝트](OceanAdventure.uproject)도 남아 있습니다.

HTML 비교판에서 직접 조작을 확인했습니다. [두 버전의 비교 결과](docs/engines.md)에서 동작과 그래픽의 차이를 확인할 수 있습니다. Unity 6000.0.62f1에서는 시작 장면과 편집 모드 렌더링을 확인했습니다. 클라우드에 활성화된 라이선스가 없어 플레이 모드와 실행 파일은 검증하지 못했습니다. 현재는 한 명이 항해하며 온라인 협동은 개발 예정입니다.

[게임 기획](docs/game-design.md) · [스토리](docs/story.md) · [개발 로드맵](docs/roadmap.md) · [에셋 출처](assets/README.md) · [테스트](tests/README.md)
