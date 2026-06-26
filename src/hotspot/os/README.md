# src/hotspot/os — 플랫폼 추상화 계층 (PAL)

OS 의존부(메모리 할당, 파일/소켓 I/O, 스레드, 실행 가능 메모리)를 격리한다.
OpenJDK의 `src/hotspot/os/{linux,windows,...}` 와 같은 자리.

```
os/
├── platform.h    공통 인터페이스 (share/ 코드는 이것만 의존)
├── host/         개발용 구현 (리눅스/맥 syscall)  <- 처음 여기서 개발
└── <내커널>/      자작 커널 syscall 구현          <- Phase 8 포팅 지점
```

`share/`의 인터프리터·GC는 `platform.h`만 호출하므로, 커널 포팅 = `os/<내커널>/`만
새로 구현하고 한 줄도 안 고친다. 이것이 호스트 우선 개발 -> 커널 포팅 전략의 핵심.
