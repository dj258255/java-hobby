# src/hotspot ROADMAP

각 Phase는 **그 자체로 완성품**이 되도록 잘랐다. "한 번에 톰캣"이 아니라,
매 단계 끝에 눈으로 확인되는 산출물(Definition of Done)이 있다.

개발 호스트 = 리눅스/맥. 자작 커널 포팅은 마지막(Phase 8)으로 미룬다.

각 Phase 표기:  목표 / 구현 / 완료기준(DoD) / 학습포인트

---

## Phase 0 — 셋업 & 포맷 이해 (준비운동)

- 목표: `.class` 바이너리 포맷을 손으로 읽을 수 있게 된다.
- 구현: `Makefile`, `src/main.c` 골격, `tests/Hello.java` 준비. `xxd Hello.class`로 헥스 덤프 관찰.
- 구현: JVM Spec Ch.4를 보며 `ClassFile` 구조체 필드 종이에 그려보기.
- 완료기준: `magic(0xCAFEBABE)`, `minor/major version`, `constant_pool_count`를 헥스에서 손으로 짚을 수 있다.
- 학습포인트: `.class`는 ELF처럼 잘 정의된 바이너리 포맷. 커널의 ELF 파싱 감각이 그대로 전이된다.

---

## Phase 1 — Class 파일 파서

- 목표: `.class` -> 메모리 내 구조체로 완전히 파싱.
- 구현: 빅엔디언 리더(u1/u2/u4), **constant pool** 11종 태그 디스패치(Utf8, Class, Methodref, NameAndType...).
- 구현: access_flags, this/super_class, interfaces, fields[], methods[], attributes(특히 `Code`).
- 완료기준: 임의의 `.class`를 파싱해 클래스명·메서드명·각 메서드의 바이트코드 바이트열을 출력(`-verbose`).
- 학습포인트: constant pool은 1-based 인덱스. Long/Double은 **슬롯 2개**를 차지(악명 높은 함정).

---

## Phase 2 — 런타임 영역 + 인터프리터 골격 -> "Hello"

- 목표: 정적 메서드만으로 산술·제어흐름·`print` 동작.
- 구현: 런타임 데이터 영역 — heap(일단 단순 bump 할당), **frame**(operand stack + local vars), thread의 frame 스택, method area.
- 구현: opcode 디스패치 루프. 최소 세트 — `iconst/bipush/sipush`, `iload/istore`, `iadd/isub/imul`, `if_icmp*`, `goto`, `invokestatic`, `ireturn/return`, `getstatic`(System.out용), `ldc`.
- 구현: 첫 **네이티브 브리지** — `print(int)` / `println(String)`를 C 함수로 연결.
- 완료기준: `Loop.java`(1~10 합 출력 같은 것)가 우리 JVM에서 정답 출력.
- 학습포인트: JVM은 **스택 머신** — 레지스터 할당이 없어 인터프리터가 CPU 에뮬보다 단순. operand stack = 커널에서 본 그 스택.

---

## Phase 3 — 객체 모델 + 메서드 호출

- 목표: 객체 생성, 필드, 상속, 가상 디스패치.
- 구현: oop 레이아웃(헤더 + 필드 슬롯), 클래스 메타에 **vtable** 구성.
- 구현: `new`, `getfield/putfield`, `invokevirtual`(vtable 조회), `invokespecial`(생성자/super), `instanceof/checkcast`.
- 구현: 클래스 로딩·링킹·`<clinit>` 초기화 순서, super 체인 따라 필드 합치기.
- 구현: 배열 — `newarray/anewarray`, `aload/astore`, `arraylength`.
- 완료기준: 다형성 테스트(`Animal a = new Dog(); a.sound();`)가 올바르게 디스패치.
- 학습포인트: `invokevirtual`의 vtable = 커널/OS의 함수 포인터 테이블과 동형. 가상 디스패치의 정체를 손으로 본다.

---

## Phase 4 — 가비지 컬렉터 (mark-sweep) [핵심 학습 목표]

- 목표: 직접 만든 GC로 힙을 회수.
- 구현: 객체 헤더에 mark 비트. **루트 집합** — 모든 thread frame의 operand stack + local vars + static 필드.
- 구현: mark(루트에서 객체 그래프 DFS/BFS 순회) -> sweep(미표시 객체 free) -> free list 또는 compaction(선택).
- 구현: 할당 실패 시 GC 트리거. `-Xlog:gc` 풍의 통계 출력.
- 완료기준: 다량 객체를 만들고 버리는 루프가 힙 고갈 없이 무한 실행. GC 전후 라이브 객체 수 검증.
- 학습포인트: **정확한(precise) GC의 난점 = 루트를 빠짐없이 찾기.** operand stack의 어떤 슬롯이 포인터인지 알아야 한다(스택맵 or 보수적 스캔). 커널 메모리 관리의 한 차원 위.

---

## Phase 5 — 예외 처리

- 목표: `throw`/`try-catch`/`finally` 동작.
- 구현: 메서드의 **exception table** 파싱, `athrow`, 핸들러 탐색하며 frame 스택 **언와인딩**.
- 구현: `Throwable` 계층, 스택 트레이스 수집, 미처리 예외 시 트레이스 출력.
- 완료기준: 중첩 try-catch와 finally가 정확한 순서로 실행.
- 학습포인트: 예외 = 비지역 제어흐름. 언와인딩은 커널의 시그널/롱점프 감각과 통한다.

---

## Phase 6 — 자작 java.* 표준 라이브러리 서브셋

- 목표: 진짜 라이브러리 코드가 우리 JVM 위에서 돈다.
- 구현: `jdk/`에 직접 작성 — `Object`, `String`(+`char[]`), `StringBuilder`, `Integer/Long`, `System`, `Math`.
- 구현: 컬렉션 — `ArrayList`, `HashMap`(자작 hashCode/equals 경로), `Iterator`.
- 구현: 이들이 필요로 하는 `native` 바닥 메서드(예: `System.arraycopy`, `Object.hashCode`)를 C로.
- 완료기준: `ArrayList`/`HashMap`을 쓰는 테스트 프로그램이 정상 동작. 문자열 연결·`toString` 동작.
- 학습포인트: 여기가 진짜 산. **OpenJDK java.base를 안 쓰고 직접 짜는 이유** = 자작 커널 위에서 돌리려면 바닥 의존을 우리가 소유해야 함.

---

## Phase 7 — I/O · 소켓 · 스레드 (네이티브 확장)

- 목표: 톰캣이 올라갈 토대 완성.
- 구현: `java.io`(최소 — InputStream/OutputStream, 파일), `java.net.Socket/ServerSocket` -> PAL 통해 호스트 소켓.
- 구현: 스레드 — `java.lang.Thread` + 네이티브 스레드(우선 호스트 pthread), 모니터/`synchronized` 최소 구현.
- 완료기준: **순수 우리 JVM만으로** TCP echo 서버가 떠서 `nc`로 접속·응답. 멀티스레드 카운터 동작.
- 학습포인트: 서블릿/톰캣의 본질 = 소켓 + 스레드 추상화. 이 Phase가 그 바닥을 깐다. 여기부터 `tomcat-hobby`가 올라탄다.

---

## Phase 8 — PAL 교체 -> 자작 커널 포팅 [최종 보스]

- 목표: 전 스택이 **자작 커널 위에서** 구동.
- 구현: `platform.h`의 모든 함수를 `platform_kernel.c`로 재구현(메모리, 파일, 소켓, 스레드 -> 자작 커널 syscall).
- 구현: freestanding 빌드(자작 libc 또는 최소 런타임), 부팅 후 JVM 실행 경로 확보.
- 구현: 자작 DB와 네이티브 링크(우리의 "JDBC").
- 완료기준: **자작 커널 -> 자작 JVM -> 자작 톰캣 -> 웹앱 -> 자작 DB** 가 한 부팅 안에서 동작.
- 학습포인트: 인터프리터·GC는 한 줄도 안 고치고 PAL만 갈아끼워 포팅 — 이게 추상화 계층을 미리 둔 보상.

---

## Phase 9 — JIT 컴파일러

핫 메서드를 기계어로 컴파일해 인터프리터보다 빠르게 실행. JVM **내부 부품**이라 별도 모듈이 아니라 `share/jit/`로 들어간다.
**인터프리터(Phase 2~7)가 완전히 안정된 뒤** 착수한다 — JIT는 인터프리터와 같은 바이트코드를 "더 빠르게" 실행할 뿐, 정확성의 기준점은 항상 인터프리터다.

### 9-1. 핫스팟 탐지 + 코드 캐시 토대

- 목표: "어디를 컴파일할지" 고르고, 기계어를 담을 실행 가능 메모리를 확보.
- 구현: 메서드별 호출 카운터 + 루프 백엣지 카운터. 임계치 넘으면 "hot" 표시.
- 구현: 코드 캐시 — 실행 권한 있는 메모리(PAL로 `mmap(PROT_EXEC)` 추상화) 할당/관리.
- 완료기준: 특정 메서드가 N회 호출되면 "JIT 대상" 로그가 뜨고, 더미 기계어를 코드 캐시에 써서 호출까지 된다.
- 학습포인트: "Just-In-Time = 자주 도는 곳만, 실행 도중에" 컴파일. 전부 컴파일(AOT)하지 않는 이유 = 한 번 도는 코드까지 번역하면 손해.

### 9-2. 템플릿 JIT (바이트코드 -> 기계어)

- 목표: 가장 단순한 방식으로 첫 기계어 생성.
- 구현: opcode 하나당 고정된 기계어 조각을 이어붙이는 template JIT(`iadd` -> "스택에서 둘 pop, 더해 push"에 해당하는 x86 조각). operand stack을 그대로 따라가는 방식.
- 구현: 인터프리터 <-> JIT 코드 간 호출 규약(calling convention) 브리지 — JIT된 메서드가 인터프리터 메서드를 부르고 그 반대도 되게.
- 완료기준: 산술 루프 메서드가 JIT되어 인터프리터 대비 측정 가능한 속도 향상. 결과값은 인터프리터와 동일.
- 학습포인트: 템플릿 JIT는 "최적화 0, 번역만". 느리지만 정확. 진짜 JVM도 1차 JIT(C1)는 이 수준에서 출발한다.

### 9-3. GC 연동 + 최적화 (심화)

- 목표: JIT 코드를 GC·예외와 안전하게 공존시키고, 속도를 더 끌어올린다.
- 구현: JIT된 프레임도 GC 루트를 노출해야 함(스택맵) — Phase 4 GC와의 정합성. JIT 코드에서의 예외 언와인딩.
- 구현(선택): 레지스터 할당(operand stack을 레지스터로), 상수 폴딩, 인라이닝 등 최적화 JIT(C2급)로 확장.
- 구현(스트레치): 역최적화(deoptimization)/OSR(on-stack replacement).
- 완료기준: GC가 도는 와중에도 JIT 코드가 안전하게 동작. 최적화 적용 후 추가 속도 향상.
- 학습포인트: JIT의 진짜 난점은 "빠른 기계어 생성"이 아니라 **GC·예외·역최적화와의 안전한 공존**. 여기서 JVM 내부의 가장 깊은 부분을 본다.

---

## 마일스톤 요약

| Phase | 한 줄 | 산출물 | 필수? |
|---|---|---|---|
| 0 | 포맷 이해 | 헥스 덤프 판독 | 필수 |
| 1 | class 파서 | 클래스/메서드 덤프 | 필수 |
| 2 | 인터프리터 골격 | **Hello / 산술 루프** | 필수 |
| 3 | 객체 모델 | 다형성 디스패치 | 필수 |
| 4 | **GC** | 무한 할당 루프 생존 | 필수 |
| 5 | 예외 | try-catch-finally | 필수 |
| 6 | 자작 stdlib | ArrayList/HashMap | 필수 |
| 7 | I/O·소켓·스레드 | **순수 JVM TCP 서버** | 필수 |
| 8 | **커널 포팅** | 전 스택 자작 부팅 | 목표 |
| 9 | **JIT** | 핫 메서드 가속 | 계획(인터프리터 안정화 후) |

진행 권장: **Phase 0~7(메인)** 으로 웹앱까지 동작 -> **Phase 8(커널 포팅)** -> **Phase 9(JIT)** 로 성능까지.
JIT는 hotspot 내부(`share/jit/`)에서 한다. javac 자작은 같은 레포의 `src/jdk.compiler`에서 병행.
