# src/jdk.compiler — javac (java-hobby 모듈)

직접 구현하는 Java 컴파일러(`javac`의 자작 버전). `.java` 소스를 읽어
`.class` 바이트코드로 번역한다. 같은 레포의 `src/hotspot`이 그 바이트코드를 실행한다.
(상위 구조는 [최상위 README](../../README.md) 참고)

---

## 1. 이 프로젝트가 뭔가

컴파일러 = **소스 코드를 다른 형태로 번역하는 프로그램.**
javac는 그중 **프론트엔드** — 사람이 쓴 `.java`를 JVM이 먹는 `.class`(바이트코드)로 바꾼다.

```
.java (소스, 사람이 작성)
   │
   v  [ jdk.compiler: 렉서 -> 파서 -> 시맨틱 -> 코드생성 ]
   │
.class (바이트코드)
   │
   v  [ hotspot: 인터프리터 ]
   │
실행
```

JVM(런타임)과는 **완전히 다른 영역**이다:

| | jdk.compiler (컴파일러) | hotspot (가상 머신) |
|---|---|---|
| 하는 일 | 소스 -> 바이트코드 (번역) | 바이트코드 -> 실행 (구동) |
| 영역 | 언어 이론 (문법, 타입, AST) | 시스템 (메모리, 스택, GC) |
| 동작 시점 | 빌드 시(실행 전) | 런타임(실행 중) |
| 같은 모노레포의 모듈 | `src/jdk.compiler` | `src/hotspot` |

---

## 2. 두 모듈이 만나는 접점: `.class` 포맷

jdk.compiler와 hotspot은 서로의 내부를 모른다. **오직 `.class` 파일 포맷 하나로만 만난다.**

- jdk.compiler: AST -> `.class` **쓰기**(emit) — constant pool 구성, 메서드별 바이트코드 생성, 파일 직렬화
- hotspot: `.class` **읽기**(parse) — 같은 포맷을 역방향으로 해석

> 둘 다 같은 스펙(JVM Spec Ch.4)을 구현하는 **거울쌍.**
> 그래서 hotspot Phase 1(파서)을 먼저 해두면 포맷을 이미 꿰고 있어, 여기 코드생성기 작성이 훨씬 수월하다.

최종 통합 검증: **내 javac가 만든 `.class`를 내 JVM이 실행해서 정답이 나온다.**

---

## 3. 언어 선택

- 테마 일관성(전부 C 자작 스택)을 위해 **C 권장.**
- 다만 javac는 **빌드 시 도구**라 자작 커널 위에서 돌 필요가 없다 — 세 모듈 중 유일하게 **언어 선택이 자유로운** 컴포넌트다(개발 호스트에서만 돌면 됨).
- 컴파일러는 트리(AST) 조작·재귀가 많아 C로 짜면 메모리 관리가 번거롭다. C로 가되, 이미 만든 자료구조 유틸(동적배열·해시맵·문자열)을 재사용하면 부담이 준다.

---

## 4. 범위 (Scope)

처음부터 Java 전체 문법을 노리지 않는다. **자작 톰캣과 웹앱이 실제로 쓰는 문법 서브셋**만 목표로 한다.

### 만든다 (초기 서브셋)

- 클래스/인터페이스 선언, 필드, 메서드, 생성자
- 기본 타입(int, boolean, char, long) + 참조 타입, 배열
- 표현식: 산술/비교/논리 연산, 메서드 호출, 필드 접근, `new`
- 제어문: `if/else`, `for`, `while`, `return`
- 상속/인터페이스/`extends`/`implements`, 가상 메서드
- `String` 리터럴, 문자열 연결(`+`)
- 예외: `try/catch/finally`, `throw`
- 패키지/`import` (최소)

### 안 만든다 (적어도 초기)

- 제네릭(generics) — 타입 소거라 초기엔 생략, 나중에
- 람다/스트림, 익명/내부 클래스
- 어노테이션 처리, 리플렉션 의존 문법
- switch 패턴 매칭 등 신문법, 가변 인자(varargs)
- 정교한 최적화(상수 폴딩 정도만 후순위로)

---

## 5. 컴파일러 파이프라인 (전형적 4단계)

```
   소스 문자열
      │
   [1] 렉서(Lexer)        문자열 -> 토큰 스트림 (예: "int", "x", "=", "3", ";")
      │
   [2] 파서(Parser)       토큰 -> AST(추상 구문 트리)
      │
   [3] 시맨틱 분석         심볼 테이블, 이름 해석, 타입 체크
      │
   [4] 코드 생성(Codegen)  AST -> 바이트코드 + constant pool -> .class 파일
      │
   .class
```

---

## 6. 모듈 디렉터리 구조 (예정)

```
src/jdk.compiler/
├── README.md            <- 이 파일
├── ROADMAP.md
└── share/
    ├── main.c           <- CLI: javac Foo.java -> Foo.class
    ├── lexer/           토큰화
    ├── parser/          AST 빌드
    ├── ast/             AST 노드 정의
    ├── sema/            심볼 테이블, 이름 해석, 타입 체크
    └── codegen/         바이트코드 생성, constant pool, .class 직렬화
```

(OpenJDK의 jdk.compiler는 Java라 `share/classes`에 있지만, 우리는 C라 `share/`에 둔다.)

---

## 7. 빌드 & 실행 (예정 인터페이스, 레포 루트에서)

```sh
make jdk.compiler           # 컴파일러 빌드 -> ./javac
./javac test/Hello.java     # 우리 컴파일러로 컴파일 -> Hello.class
./jvm Hello                 # 같은 레포의 hotspot으로 실행 (최종 통합)
```

검증 전략: 같은 `.java`를 **실제 javac**로도 컴파일해 우리 결과(`.class` 구조·실행 결과)와 비교(differential testing).

---

## 8. 진행 전제 / 우선순위

- 이 모듈은 **메인 라인이 아니라 추가 도전**이다. 우선순위:
  1. hotspot(인터프리터) -> tomcat-hobby -> 웹앱  (메인, 실제 javac 사용)
  2. **그 다음** jdk.compiler (컴파일러 공부)
- hotspot Phase 1(`.class` 파서)을 끝내고 시작하면 `.class` 포맷을 이미 알아서 코드생성이 쉬워진다.

---

## 9. 참고 자료

- *The Java Virtual Machine Specification* — Ch.4(`.class` 포맷, 코드생성 타깃). hotspot과 공유하는 1차 출처.
- *The Java Language Specification* — 문법/타입 규칙의 1차 출처(필요한 절만 발췌).
- *Crafting Interpreters* (Robert Nystrom) — 렉서·파서·AST의 가장 친절한 입문(무료 온라인).
- *Engineering a Compiler* / 드래곤북 — 시맨틱·코드생성 깊이 들어갈 때.

---

자세한 단계별 계획은 [ROADMAP.md](./ROADMAP.md) 참고.
