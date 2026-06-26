# src/java.base — 자작 java.* 표준 라이브러리 서브셋

JVM이 실행할 **최소 Java 표준 라이브러리**를 직접 작성하는 모듈. OpenJDK의 `java.base`를
쓰지 않는다(glibc/리눅스 의존이라 자작 커널 위에서 못 씀). 대신 **웹앱이 실제로 쓰는
클래스만** 여기에 Java로 작성하고, 바닥의 `native` 메서드는 hotspot(C)이 구현한다.

소스는 `share/classes`(.java), 네이티브 구현은 `share/native`(C)에 둔다.

## 왜 hotspot과 같은 레포(모듈)인가

java.base는 **JVM의 런타임 라이브러리**다. hotspot은 `java.lang.Object`/`String` 없이는
아무것도 실행할 수 없어 사실상 분리 불가. 그래서 같은 모노레포 안에 hotspot과 나란히 둔다
(OpenJDK도 `src/hotspot`과 `src/java.base`가 한 레포). 톰캣은 그 위에서 도는 앱이라 별도 저장소.

## 네이티브 계약 (hotspot이 C로 구현해야 하는 메서드)

여기 `native` 메서드 = `src/hotspot`과 `share/native`가 채워야 할 구멍. 현재 최소 집합:

| 클래스 | 네이티브 메서드 | JVM이 할 일 |
|---|---|---|
| `java.io.PrintStream` | `printString(String)` | PAL을 통해 호스트/커널의 write로 문자열 출력 |
| `java.lang.Object` | `hashCode()` | 객체 식별 해시 반환(주소 기반 등) |
| `java.lang.System` | `arraycopy(...)` | 배열 구간 복사 (후속 단계) |

## 빌드 / 로드

```sh
# (개발 초기) 실제 javac로 서브셋을 .class로 컴파일
javac -d build/java.base $(find src/java.base/share/classes -name '*.java')
# hotspot이 부팅 시 build/java.base 를 클래스패스로 로드
```

나중에 `src/jdk.compiler`(자작 javac)가 완성되면 이 컴파일을 자작 컴파일러로 대체할 수 있다.

## 성장 방향

- 지금(Phase 2 대비): `Object`, `String`, `System`, `PrintStream` — "Hello"를 찍는 최소.
- Phase 6: `StringBuilder`, `Integer/Long`, `Math`, `ArrayList`, `HashMap`, `Iterator`.
- Phase 7: `java.io`(스트림/파일), `java.net.Socket/ServerSocket`, `Thread`.

필요할 때 클래스를 추가한다. 전체 표준 라이브러리를 미리 만들지 않는다.
