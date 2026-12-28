# GitHub에서 변경 사항 검토하기

Git은 파일의 변경 이력을 기록하고 GitHub는 그 기록을 공유하는 곳입니다. 이 저장소는 이미 초기화되어 있어 git init을 다시 실행할 필요가 없습니다.

## 첫 번째 Pull Request

Pull Request(PR)는 작업 브랜치의 변경을 검토하고 기본 브랜치에 반영할지 결정하는 요청입니다. 첫 PR에서는 빈 기준 커밋이 있는 main과 문서 10개를 추가한 docs/project-setup을 비교합니다.

1. GitHub 저장소의 Pull requests 탭에서 해당 PR을 엽니다.
2. 대상(base)이 main이고 작업 브랜치(compare)가 docs/project-setup인지 확인합니다.
3. Files changed에서 파일별 내용을 읽습니다. 변경 요청은 댓글로 남길 수 있습니다.
4. 검토만 할 때는 Merge pull request와 자동 병합 버튼을 누르지 않습니다.

## 이후 작업

첫 PR이 병합된 뒤 새 작업을 시작할 때 사용합니다. git status에 기존 변경이 있으면 먼저 해당 작업을 보존하세요.

```bash
git status
git fetch origin
git switch -c docs/update-guide origin/main
```

위 브랜치 이름은 예시입니다. README.md를 수정했다면 다음과 같이 대상 파일을 선택하고 변경 내용을 확인한 뒤 기록을 올립니다.

```bash
git add README.md
git diff --cached
git diff --cached --check
git commit -m "프로젝트 안내 갱신"
git push -u origin docs/update-guide
```

GitHub에서 Compare & pull request를 선택하고 대상이 main인지 확인합니다. 제목과 설명을 작성한 뒤 Create pull request를 누릅니다. 권한 오류가 나면 연결 계정과 저장소 접근 권한을 확인하세요. 강제 푸시를 사용하거나 토큰을 채팅에 붙여 넣지 마세요.
