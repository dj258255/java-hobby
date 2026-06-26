# src/hotspot/cpu — CPU별 코드

CPU 아키텍처에 의존하는 코드. OpenJDK의 `src/hotspot/cpu/{x86,aarch64,...}` 와 같은 자리.

주로 **JIT(Phase 9)** 에서 사용한다 — 바이트코드를 기계어로 번역할 때 대상 CPU의
명령어 인코딩이 필요하기 때문. 인터프리터(Phase 0~7)까지는 CPU 독립적이라 거의 비어 있다.

```
cpu/
└── x86_64/      JIT codegen (Phase 9에서 채움)
```
