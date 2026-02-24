# 🖥️ sysmon

**Linux 실시간 시스템 모니터 — ncurses TUI**

`/proc` 파일시스템을 읽어 CPU·메모리·네트워크·프로세스 상태를 **컬러 TUI**로 실시간 시각화하는 C 프로그램입니다.

---

## 📸 스크린샷

```
╔══════════════════ sysmon v1.0 ══════════════════╗
║  CPU                              Memory         ║
║  Total [||||||||......] 67%       RAM  3.2G/8G   ║
║  Core0 [||||...........]  34%     [||||....] 40% ║
║  Core1 [||||||||||.....]  83%     SWAP 0G / 2G   ║
╠═══════════════════════════════════════════════════╣
║  NET  [eth0] ↓45.6K/s ↑12.3K/s                   ║
╠═══════════════════════════════════════════════════╣
║  PID      NAME                  CPU%   MEM%       ║
║  1234     chrome                12.3   5.1        ║
║  5678     python3                8.7   2.3        ║
╚═══════════════════════════════════════════════════╝
  [q]Quit [↑↓]Scroll [c]CPU [m]MEM [p]PID
```

---

## 🛠️ 기술 스택

| 분야 | 기술 |
|------|------|
| 언어 | C (C11 표준) |
| 플랫폼 | Linux (POSIX) |
| UI | ncurses (컬러 바 그래프, 실시간 갱신) |
| 데이터 소스 | `/proc/stat`, `/proc/meminfo`, `/proc/net/dev`, `/proc/[pid]/stat` |
| 빌드 | Makefile / GCC |

---

## 🏗️ 프로젝트 구조

```
sysmon/
├── src/
│   ├── main.c       # 메인 루프 (시그널 핸들링, 1초 갱신)
│   ├── cpu.c/.h     # /proc/stat 파싱 → 코어별 CPU 사용률 계산
│   ├── mem.c/.h     # /proc/meminfo 파싱 → RAM/Swap 사용량
│   ├── proc.c/.h    # /proc/[pid]/stat 파싱 → 프로세스 CPU%/MEM%
│   ├── net.c/.h     # /proc/net/dev 파싱 → 인터페이스별 KB/s
│   └── ui.c/.h      # ncurses 렌더링 (컬러 바, 키보드 입력)
└── Makefile
```

---

## ⚙️ 핵심 구현 내용

### 1. CPU 사용률 계산
- `/proc/stat`에서 코어별 `user`, `nice`, `system`, `idle` 등의 jiffies 값을 읽고
- 이전 값과의 **델타**를 계산하여 실시간 사용률(%) 산출

### 2. 프로세스별 CPU% 추적
- `/proc/[pid]/stat`에서 `utime`, `stime` 파싱
- `clock_gettime(CLOCK_MONOTONIC)` 기반 경과 시간과 `sysconf(_SC_CLK_TCK)`를 이용한 정밀 계산

### 3. 네트워크 I/O 속도
- `/proc/net/dev`에서 `rx_bytes`, `tx_bytes` 읽기
- 이전 샘플과의 차이를 경과 시간으로 나눠 **KB/s** 단위로 표시

### 4. ncurses 컬러 TUI
- 사용률에 따라 **초록(~50%) → 노랑(~80%) → 빨강(80%+)** 자동 색상 변경
- `ACS_HLINE` 박스 문자로 섹션 분리
- 1초 간격 `timeout()` + `getch()`로 논블로킹 입력 처리

---

## 🚀 빌드 및 실행

### 사전 요구사항

```bash
sudo apt install -y gcc libncurses-dev make
```

### 빌드 및 실행

```bash
make
./sysmon
```

### 조작법

| 키 | 기능 |
|----|------|
| `q` | 종료 |
| `↑` `↓` | 프로세스 목록 스크롤 |
| `c` | CPU 사용률 순 정렬 |
| `m` | 메모리 사용률 순 정렬 |
| `p` | PID 순 정렬 |

---

## 📝 개발 환경

- **환경**: WSL2 (Ubuntu 22.04) + GCC 11 + ncurses 6.3
- **언어**: C (C11)
