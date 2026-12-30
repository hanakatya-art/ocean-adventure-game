# 에셋 출처

1.0에서는 이 프로젝트에서 제작하고 사용자가 보관한 `Bori-Play-0.5.zip`의 모델, 재질, 해저 지형과 화면 효과를 사용한다. 원본에 포함된 브라우저용 모델에서 공용 이미지를 제 위치에 복원했다. 0.6의 별도 모델 생성 코드와 결과물은 [0.6 브랜치](https://github.com/hanakatya-art/ocean-adventure-game/tree/feature/voyage-0.6/assets/Originals)에 남아 있다.

| 게임에 쓰는 파일 | 출처와 용도 |
| --- | --- |
| [Bori.glb](../Content/FirstSea/Models/Bori.glb), [Windward.glb](../Content/FirstSea/Models/Windward.glb), [Corsair.glb](../Content/FirstSea/Models/Corsair.glb) | 0.5 보리, 윈드워드호와 해적선, 포와 수레, 파손 부위 |
| [섬과 암초](../Content/FirstSea/Models/), [Hazards.bin](../Content/FirstSea/Hazards.bin), [재질과 수심 이미지](../Content/FirstSea/Maps/) | 0.5 해역, 해도와 충돌 판정, 목재, 금속, 직물, 지형과 물결 |
| [Equipment.glb](../Content/FirstSea/Models/Equipment.glb) | [장비 생성 코드](Originals/equipment.py)와 [모델 작성 코드](Originals/geometry.py)로 제작한 검, 권총, 망원경, 표적, 망치, 판자와 발판 |
| [Refit.glb](../Content/FirstSea/Models/Refit.glb) | [범선 부품 분리 코드](Originals/refit.py)로 원본 윈드워드호의 활대와 격자문, 갑판을 나누고 밧줄, 경첩과 손잡이를 추가 |
| [Hold.glb](../Content/FirstSea/Models/Hold.glb) | [선창 제작 코드](Originals/hold.py)에서 직접 만든 사다리, 목재 늑골, 등불, 선창과 화물, 펌프, 파손과 배수 부품. 원래 배의 재질을 공유한다. |
| [Angler.glb](../Content/FirstSea/Models/Angler.glb), [TideGate.glb](../Content/FirstSea/Models/TideGate.glb) | [첫 항해 소품 코드](Originals/expedition.py)로 직접 만든 대나무 낚싯대, 줄, 찌, 은빛고기, 석문과 청동 종 |
| [Rescue.glb](../Content/FirstSea/Models/Rescue.glb) | [구조줄 제작 코드](Originals/rescue.py)로 만든 줄 12마디와 묶음, 물에 뜨는 고리 |
| [Unity 재질과 화면 효과](../Unity/Assets/Resources/) | 이 프로젝트의 원본 색, 표면, 잔물결과 해안 자료 및 공용 파도 식으로 제작 |
| [Unity 효과음](../Unity/Assets/Runtime/SeaSounds.cs) | 포성, 물소리, 밧줄과 종소리를 직접 합성 |
| [한글 글꼴](../Unity/Assets/Resources/Fonts/NotoSansKR-Bold.otf) | Noto Sans CJK KR Bold의 한글·라틴 문자와 일부 기호를 추린 파일. [SIL 공개 글꼴 라이선스 1.1](../Unity/Assets/Resources/Fonts/OFL.txt) 적용 |
| [돛과 깃발](../Source/OceanAdventure/SailCloth.h), [선창 수면](../tools/viewer/bilge.frag.glsl) | 원본 모델과 물결 이미지를 이용해 실행 중에 바람과 파도에 따른 변화를 계산 |
| [화면 효과](../tools/viewer/) | 0.5의 하늘, 파도, 젖은 표면, 반사와 석양 효과를 100km 해역에 적용 |
| [브라우저 효과음](../tools/viewer/sound.js) | 충돌, 망치질, 발사, 누수와 배수, 입질과 종소리를 실행 중 합성 |

[원본 복원 코드](Originals/restore.py)는 압축 파일의 SHA-256 검증값 `421a511353e287756de55d542e30574f2ed4a63a695ca1d262a21a63ddb223cf`를 확인하고 게임을 실행하지 않고 데이터를 읽는다. 저장소에 복원본이 있으므로 실행할 때 원본 압축 파일이 필요하지 않다.

0.8과 0.9의 추가 모델과 효과는 이 프로젝트에서 제작했다. 1.0의 검술과 발사 반동은 [동작 계산 코드](../Source/OceanAdventure/DeckRig.cpp)에서 기존 모델의 관절과 장비를 움직여 표현한다. [항해 사료](../docs/game-design.md)는 범선 운용을 조사하는 데만 이용했다. 외부 모델, 사료의 삽화, 녹음은 게임에 포함하지 않았다.

브라우저판은 Three.js를 사용한다. MIT 라이선스의 저작권 고지와 이용 조건을 HTML 안에 포함한다.
