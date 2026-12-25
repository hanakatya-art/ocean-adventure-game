# 엔진 선택 검토

가정은 초보 개발자 한 명, PC용 온라인 협동, 사실적인 바다와 귀여운 선원의 조합이다. 아래는 문서 기반 비교이며 실제 성능 측정은 아직 하지 않았다.

| 기준 | Unreal Engine | Unity | Godot |
| --- | --- | --- | --- |
| 첫 학습 | 블루프린트로 동작을 시각적으로 연결할 수 있다. 복잡한 구조와 C++ 학습 부담이 있다. | C#과 장면에 기능을 붙이는 컴포넌트 방식을 익혀야 한다. | GDScript와 작은 장면 단위로 시작하기 쉽다. |
| 바다와 배 | Water 시스템과 고급 조명에 강점이 있다. 목표 PC 사양을 일찍 확인해야 한다. | 렌더링 방식에 따라 물 표현과 비용이 달라진다. 단순한 수면부터 시작하기 좋다. | 간단한 수면은 직접 구성하기 좋다. 정교한 파도와 부력은 추가 작업이 필요하다. |
| 온라인 협동 | 서버에서 상태를 전달하는 복제 기능이 내장돼 있다. | Netcode for GameObjects와 Relay를 조합해 방 접속을 시험할 수 있다. | 고수준 네트워크 API가 있다. 인터넷 방 연결과 중계 방식은 별도 검토가 필요하다. |
| 비용과 운영 | 상용 출시 전 로열티 조건 확인 | Personal 이용 자격과 온라인 서비스 사용료 확인 | MIT 라이선스. 배포 시 고지와 별도 서버 비용 확인 |

## 우선 비교할 후보는 Unreal Engine과 Unity

사실적인 바다와 조명이 중요해져 Unreal Engine을 먼저 검토한다. 동시에 확인할 과제는 움직이는 배 위에서 여러 사람이 걸으며 같은 장치를 조작할 때 모두에게 같은 결과가 보이게 하는 일이다. Unity는 C#으로 게임 규칙을 작성하고 공식 네트워크 패키지로 친구 초대와 상태 공유를 단계별로 시험하기 좋다. 패키지 버전 호환과 온라인 서비스 설정에 학습 시간이 든다. 어떤 후보에서도 갑판 위 이동과 배 흔들림을 함께 검증해야 한다.

공개 소스와 가벼운 편집기가 우선이면 Godot을 먼저 검토한다. 엔진은 **미확정**이다.

## 선택 전 확인

개발 PC 사양, 예산, 원하는 그래픽 예시를 기록한다. 사용자가 시험을 승인하면 후보별로 같은 단순한 배에서 두 명이 걷고 키를 교대하는 장면을 비교한다. 같은 석양과 폭풍 조건에서 파도 속 해적선과 귀여운 선원의 표정이 잘 보이는지도 확인한다. 제작 시간, 화면 끊김, 위치 어긋남, 방 접속 난이도를 기록한 뒤 선택한다.

공식 자료 — [Unreal 네트워크](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-and-multiplayer-in-unreal-engine) · [Unity 네트워크](https://docs-multiplayer.unity3d.com/) · [Godot 네트워크](https://docs.godotengine.org/en/stable/tutorials/networking/high_level_multiplayer.html)

출시 전 최신 조건 — [Unreal](https://www.unrealengine.com/license) · [Unity](https://unity.com/products/unity-personal) · [Godot](https://godotengine.org/license/)
