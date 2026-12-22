# 플로우차트

코드를 읽고 다시 그린 도표입니다. 도형의 이름은 실제 함수 이름과 같습니다.

## 2023년 과제 코드 (`original/galaga_2023.c`)

```mermaid
flowchart TD
  A([시작]) --> B[우주선, 총알 10발, 적 5기 초기화]
  B --> C[우주선 그리기]
  C --> D{눌린 키}
  D -->|W A S D| E[한 칸 이동]
  D -->|Space| F[빈 총알 칸 하나 사용]
  D -->|Q| Z([종료])
  D -->|없음| G
  E --> G[총알을 그리고 한 칸 위로]
  F --> G
  G --> H{총알과 적의 좌표가 같은가}
  H -->|예| I[총알과 적 제거]
  H -->|아니요| J
  I --> J[없어진 적을 맨 위에 다시 생성]
  J --> K[적 가로 이동, 벽에 닿으면 한 줄 아래로]
  K --> L{적이 바닥에 닿았는가}
  L -->|예| Y([게임 종료])
  L -->|아니요| M[100ms 대기 후 화면 전체 지우기]
  M --> C
```

## 최종 과제 복원본 (`restored/galaga_final.c`)

최종 보고서 3장의 구성인 초기화, 메인 루프, 종료를 따랐습니다.

```mermaid
flowchart TD
  A([시작]) --> B[initGame: 우주선과 적 15기 배치]
  B --> C[movePlayer]
  C --> D[Playerfire]
  D --> E[Hitcheck]
  E --> F[enemy]
  F --> G[Hitcheck]
  G --> H{적이 바닥에 닿았는가}
  H -->|예| X([GAME OVER])
  H -->|아니요| I[Enemyfire]
  I --> J{플레이어가 맞았는가}
  J -->|예| X
  J -->|아니요| K[GameClearCheck]
  K --> L{남은 적이 없는가}
  L -->|예| Y([GAME CLEAR])
  L -->|아니요| M[화면에 그리고 40ms 대기]
  M --> C
```

### Playerfire

```mermaid
flowchart TD
  A([시작]) --> B[살아 있는 총알을 한 칸 위로]
  B --> C{맨 위에 닿았는가}
  C -->|예| D[총알 제거]
  C -->|아니요| E
  D --> E{Space를 눌렀고 발사 간격이 지났는가}
  E -->|아니요| Z([끝])
  E -->|예| F{빈 총알 칸이 있는가}
  F -->|아니요| Z
  F -->|예| G[우주선 위에 총알 생성]
  G --> Z
```

### enemy

```mermaid
flowchart TD
  A([시작]) --> B{3프레임마다 오는 차례인가}
  B -->|아니요| Z([0 반환])
  B -->|예| C{다음 칸이 벽인가}
  C -->|예| D[방향을 바꾸고 한 줄 아래로]
  C -->|아니요| E[가로로 한 칸 이동]
  D --> F{바닥에 닿았는가}
  E --> F
  F -->|예| Y([1 반환])
  F -->|아니요| Z
```

### Enemyfire

```mermaid
flowchart TD
  A([시작]) --> B[적 총알을 한 칸 아래로]
  B --> C{플레이어와 좌표가 같은가}
  C -->|예| Y([1 반환])
  C -->|아니요| D{15프레임마다 오는 차례인가}
  D -->|아니요| Z([0 반환])
  D -->|예| E[플레이어와 가로로 가장 가까운 적 선택]
  E --> F[빈 칸이 있으면 총알 생성]
  F --> Z
```

## 2026년 개선판의 한 틱 (`game_update`)

```mermaid
flowchart TD
  A([키 입력]) --> B{게임 진행 중}
  B -->|아니요| C{시작 키}
  C -->|예| D[game_start]
  C -->|아니요| Z([끝])
  D --> Z
  B -->|예| E[move_ship]
  E --> F[player_fire]
  F --> G[move_enemies: 대열 이동, 급강하, 복귀]
  G --> H[enemy_fire]
  H --> I[hit_check]
  I --> J{우주선이 맞았는가}
  J -->|예| K[lose_life: 목숨이 0이면 게임 오버]
  J -->|아니요| L[game_clear_check]
  K --> L
  L --> M{적이 모두 사라졌는가}
  M -->|아니요| Z
  M -->|3웨이브 미만| N[다음 웨이브]
  M -->|3웨이브| O[게임 클리어]
  N --> Z
  O --> Z
```

## 충돌 판정 (`bodies_hit`)

```mermaid
flowchart LR
  A[두 물체의 이전 좌표와 현재 좌표] --> B[이동 전후의 좌표 차이 계산]
  B --> C{가로 차이의 범위가 판정 폭과 겹치는가}
  C -->|아니요| N([충돌 아님])
  C -->|예| D{세로 차이의 범위가 판정 높이와 겹치는가}
  D -->|아니요| N
  D -->|예| Y([충돌])
```
