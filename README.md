# java-hobby

밑바닥부터 직접 구현하는 **Java 플랫폼** — VM + 컴파일러 + 표준 라이브러리.
실제 `openjdk/jdk` 저장소 구조를 따른다(VM·컴파일러·라이브러리를 한 레포에).

자작 커널·DB와 통합해 **자작 스택만으로 실제 웹 애플리케이션을 돌리는 것**이 최종 목표.

---

## 1. 왜 한 레포(모노레포)인가

실제 OpenJDK도 단일 저장소 `openjdk/jdk` 안에 VM·컴파일러·라이브러리가 함께 있다.
예전엔 8개로 쪼개져 있었으나(JDK Forest) 분리가 불편해 **JEP 296으로 하나로 합쳤다.**
세 부품은 `.class` 포맷과 표준 라이브러리라는 계약을 공유하므로 같이 두는 게 자연스럽다.

반면 **톰캣은 별도 저장소**다(Apache Tomcat이 OpenJDK 밖이듯). 플랫폼을 "구현"하는 게
아니라 그 위에서 "도는 앱"이라서. 커널·DB도 같은 이유로 별도.

```
java-hobby/      <- 이 레포 (openjdk/jdk 에 대응)
tomcat-hobby/    <- 플랫폼 위 앱 (Apache Tomcat 에 대응, 별도)
kernel-hobby/    <- 하위 시스템 (별도)
db-hobby/        <- 하위 시스템 (별도)
```

## 2. 디렉터리 구조 (OpenJDK 규약)

```
java-hobby/
├── src/
│   ├── hotspot/             JVM (C)              [openjdk: src/hotspot]
│   │   ├── share/           포터블 코어 (classfile·interp·oop·gc·jit)
│   │   ├── os/              PAL: os/host, os/<내커널>  <- 커널 포팅 지점
│   │   └── cpu/             JIT codegen (CPU별, 후반)
│   ├── java.base/           표준 라이브러리        [openjdk: src/java.base]
│   │   └── share/
│   │       ├── classes/     자작 java.* (.java)
│   │       └── native/      네이티브 메서드 (C)
│   └── jdk.compiler/        javac (C)            [openjdk: src/jdk.compiler]
│       └── share/           lexer·parser·sema·codegen
├── make/                    빌드 시스템
└── test/                    단계별 .java 샘플
```

`share` / `os` / `cpu` 분리는 OpenJDK의 규약이자 곧 우리의 **PAL**이다:
`share`=플랫폼 독립, `os`=OS별(커널 포팅), `cpu`=CPU별(JIT).

## 3. 세 모듈

| 모듈 | 무엇 | 언어 | 문서 |
|---|---|---|---|
| `src/hotspot` | 바이트코드 실행 VM (인터프리터·GC·JIT) | C | [README](src/hotspot/README.md) · [ROADMAP](src/hotspot/ROADMAP.md) |
| `src/java.base` | 자작 java.* 표준 라이브러리 서브셋 | Java + C | [README](src/java.base/README.md) |
| `src/jdk.compiler` | `.java` -> `.class` 컴파일러(javac) | C | [README](src/jdk.compiler/README.md) · [ROADMAP](src/jdk.compiler/ROADMAP.md) |

OpenJDK의 jdk.compiler는 Java로 자기 호스팅하지만, 우리는 **C로** 구현한다.

## 4. 전체 흐름

```
.java ─[jdk.compiler]-> .class ─[hotspot 인터프리터]-> 실행
                          │                      └─[hotspot JIT]-> 핫 메서드 기계어
                       java.base(.java->.class)도 hotspot이 로드
```

## 5. 진행 순서

1. `hotspot` 인터프리터 (Phase 0~7) — Hello -> 객체 -> GC -> 예외 -> 표준 라이브러리 -> I/O·소켓
2. `hotspot` 커널 포팅 (Phase 8) — `os/<내커널>` 구현
3. `hotspot` JIT (Phase 9)
4. `jdk.compiler` — 실제 javac를 자작 컴파일러로 점진 대체

자세한 단계는 각 모듈의 ROADMAP 참고. 현재는 **설계·구조 단계**이며 코드는 아직 없다.
