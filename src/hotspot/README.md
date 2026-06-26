# src/hotspot — JVM (java-hobby 모듈)

C로 직접 구현하는 JVM(Java Virtual Machine). java-hobby 모노레포의 런타임 모듈.
자작 커널, 자작 DB와 통합해 **자작 스택만으로 실제 웹 애플리케이션을 돌리는 것**이 최종 목표.
(상위 구조·다른 모듈은 [최상위 README](../../README.md) 참고)

---

## 1. 이 프로젝트가 뭔가

`.class` 바이트코드를 읽어서 **실행하는 가상 머신**을 C로 밑바닥부터 짠다.
컴파일러(`javac`)는 만들지 않는다 — 실제 `javac`로 `.java`를 `.class`로 컴파일하고,
그 `.class`를 **우리 JVM이 실행**한다.

```
.java  ──[javac (실제 거 사용)]──>  .class (바이트코드)  ──[우리 JVM (C)]──>  실행
        프론트엔드 (안 만듦)                                런타임 (이걸 만든다)
```

### 큰 그림: 수직 통합 스택

이 JVM은 외딴 섬이 아니라, 직접 만든 부품들을 잇는 가운데 토막이다.

```
        웹 애플리케이션 (.java, 직접 작성)
              │ uses
        자작 톰캣 / 서블릿 (.java)   <- tomcat-hobby 저장소(별도)
              │ uses
        자작 java.* 서브셋 (src/java.base, .java + native)
              │ native 메서드 호출 v
   ┌──────────┴───────────────────────────────┐
   │   우리 JVM (C)  <- 이 모듈 (src/hotspot)      │
   │   · class 파서   · 바이트코드 인터프리터        │
   │   · 객체 모델     · mark-sweep GC             │
   │   · 네이티브 브리지  · 플랫폼 추상화 계층(PAL)    │
   └──────────┬────────────────────────┬────────┘
              │ socket/file syscall     │ 직접 C 함수 호출
              v                         v
        자작 커널 (C)               자작 DB (C)   <- 이게 우리의 "JDBC"
```

핵심 통합 포인트

- 우리의 "JDBC 드라이버" = `native` 메서드가 자작 DB의 C 함수를 **직접 호출**. 네트워크 프로토콜 불필요.
- 톰캣의 소켓 = `java.net.Socket`의 네이티브가 커널의 socket syscall 호출.

---

## 2. 왜 C인가

| 후보 | 장점 | 이 프로젝트에서의 결정적 문제 |
|---|---|---|
| **C (선택)** | 자작 커널/DB와 **통합·링크 가능**, freestanding으로 커널 위 구동 가능, GC를 손으로 구현 | 메모리 안전망 없음(댕글링 포인터 직접 디버깅) |
| Rust | 메모리 안전, GC 직접 구현 학습 | 자작 C 스택과 통합 시 외딴 섬이 됨 |
| Go | 자료 풍부 | **GC가 언어 내장 -> GC 직접 구현 학습이 사라짐**, 커널 통합 불가 |

"전부 내가 만든 C 스택" 목표에서는 **C가 유일하게 말이 되는 선택.**
이미 C로 커널·DB를 만들며 자료구조 유틸을 손에 쥐고 있으므로, C의 최대 단점(보일러플레이트)은 이미 절반 해결됨.

---

## 3. 범위 (Scope)

### 만든다 (In scope)

- `.class` 파일 파서 (constant pool, fields, methods, attributes)
- 런타임 데이터 영역 (heap, JVM stack/frame, method area, pc)
- 바이트코드 인터프리터 (산술·제어흐름·메서드 호출·객체·배열)
- 클래스 로딩 · 링킹 · 초기화
- 객체 모델 + 가상 디스패치(vtable)
- **mark-sweep 가비지 컬렉터 (직접 구현)** — 핵심 학습 목표
- 예외 처리 (exception table 기반 스택 언와인딩)
- 네이티브 메서드 브리지
- **자작 java.* 표준 라이브러리 서브셋** (웹앱이 쓰는 만큼만)
- 플랫폼 추상화 계층(PAL) -> 리눅스에서 개발 후 자작 커널로 포팅 (`os/`)
- **JIT 컴파일러** (`share/jit/`) — 인터프리터 안정화 후 후반 단계(Phase 9)에서

### 안 만든다 (Out of scope, 적어도 초기)

- 컴파일러(`javac`) — 실제 거 사용. 단 직접 만들기는 **같은 레포의 `src/jdk.compiler` 모듈로 진행**
- IDE — 무관
- 풀 바이트코드 검증기(verifier) — 초기엔 신뢰하고 생략
- OpenJDK `java.base` 그대로 로드 — glibc/리눅스 의존이라 자작 커널과 안 맞음. **자작 서브셋으로 대체.**

---

## 4. 표준 라이브러리 전략 (가장 중요한 설계 결정)

진짜 어려운 산은 인터프리터가 아니라 **표준 라이브러리**다.

OpenJDK의 `.class`(java.base)는 glibc/리눅스 syscall에 깊게 묶여 있어 자작 커널 위에서 못 쓴다.
그래서:

> **웹앱이 실제로 쓰는 클래스만** 직접 Java로 작성한다.
> `javac`로 컴파일 -> 바닥 `native` 메서드는 PAL(->커널 syscall)로 연결.

처음 필요한 최소 집합 예시:
`java.lang.Object`, `String`, `Integer`, `System`, `StringBuilder`,
`java.util.ArrayList`, `HashMap`, `java.io.*`(최소), `java.net.Socket/ServerSocket`.

이렇게 하면 수직 전체를 소유하고, 자작 커널 위에서도 돈다.

---

## 5. 개발 전략: 호스트 먼저, 커널은 나중에

처음부터 자작 커널 위에서 개발하면 반복 속도가 지옥. HotSpot의 `os::` 추상화처럼:

- OS 의존부(메모리 할당, 파일/소켓 I/O, 스레드)를 **`os/platform.h` 인터페이스 하나로 격리**
- **개발은 리눅스/맥에서** -> `os/host/`로 구현 (빠른 iteration)
- 나중에 `os/<내커널>/`만 갈아끼우면 자작 커널로 **포팅**. share의 인터프리터·GC는 한 줄도 안 건드림

OpenJDK의 `src/hotspot/{share,os,cpu}` 규약을 그대로 쓴다 — `share`=포터블, `os`=PAL, `cpu`=JIT.

---

## 6. 모듈 디렉터리 구조 (예정)

```
src/hotspot/
├── README.md            <- 이 파일
├── ROADMAP.md           <- 단계별 상세 로드맵
├── share/               포터블 코어 (OS·CPU 독립)
│   ├── classfile/       .class 파서 (constant pool, attributes...)
│   ├── runtime/         heap, frame, thread, method area
│   ├── interp/          바이트코드 인터프리터 (opcode 디스패치)
│   ├── oop/             객체 모델 (object/class/array layout, vtable)
│   ├── gc/              mark-sweep
│   ├── jit/             JIT (Phase 9, 핫스팟·코드캐시·codegen)
│   └── native/          네이티브 메서드 디스패치
├── os/                  PAL: platform.h + host/ + <내커널>/
└── cpu/                 CPU별 JIT codegen (후반)
```

자작 java.* 서브셋(.java)과 네이티브 구현(C)은 별도 모듈 `src/java.base`에 있다.

---

## 7. 빌드 & 실행 (예정 인터페이스, 레포 루트에서)

```sh
make hotspot               # JVM 빌드 (C) -> ./jvm
make java.base             # 자작 java.* 서브셋을 javac로 .class 컴파일
javac test/Hello.java      # 테스트 클래스 컴파일
./jvm test/Hello           # 우리 JVM으로 실행
```

---

## 8. 용어 사전 (헷갈리지 않게)

| 용어 | 뜻 |
|---|---|
| **컴파일러(javac)** | 소스->바이트코드. hotspot은 안 만듦(실제 거 사용). 직접 구현은 `src/jdk.compiler` 모듈 |
| **IDE** | 편집기+빌드+디버거 GUI. 컴파일러와 **다른 개념**, 이 프로젝트와 무관 |
| **JVM** | 바이트코드 실행기. **이게 본체** |
| **JIT** | JVM 내부의 바이트코드->기계어 런타임 컴파일러. 선택적 최후 단계 |
| **PAL** | Platform Abstraction Layer. OS 의존부 격리 계층 |
| **oop** | ordinary object pointer. 힙 객체 표현 |
| **vtable** | 가상 메서드 디스패치 테이블 (`invokevirtual`) |

---

## 9. 참고 자료

- **(Go로) 직접 만들며 배우는 JVM** (자체 제작서, 장슈훙) — 진행 순서·아키텍처 참고. 설계는 언어 불문 거의 그대로 번역됨.
- **JVM 밑바닥까지 파헤치기** (深入理解Java虚拟机, 저우즈밍) — **이론서**(구현X). GC/클래스로딩 깊게 이해할 때 사전처럼 참조.
- *The Java Virtual Machine Specification* — Ch.4(class 포맷), Ch.6(opcode 사전). **1차 출처.**
- 학습용 구현체: [andreabergia/rjvm](https://github.com/andreabergia/rjvm)(Rust), [hextriclosan/rusty-jvm](https://github.com/hextriclosan/rusty-jvm)(Rust+JNI), [zserge: toy JVM](https://zserge.com/posts/jvm/)(C, 짧고 좋음)

---

자세한 단계별 계획은 [ROADMAP.md](./ROADMAP.md) 참고.
