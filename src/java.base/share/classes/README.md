# src/java.base/share/classes — 자작 java.* 소스 (.java)

표준 라이브러리 서브셋의 Java 소스. OpenJDK처럼 **패키지 = 디렉터리** 구조로 둔다.

```
share/classes/
└── java/
    ├── lang/    Object, String, System, StringBuilder, Integer, Math ...
    ├── io/      PrintStream, InputStream/OutputStream ...
    ├── util/    ArrayList, HashMap, Iterator ...
    └── net/     Socket, ServerSocket (Phase 7)
```

여기 `.java`의 `native` 메서드 구현은 `../native/`(C)에 둔다. 빌드 시 javac로 컴파일해
hotspot이 로드한다(초기엔 실제 javac, 나중엔 jdk.compiler로 대체 가능).

코드는 아직 작성하지 않는다 — JVM 네이티브 브리지(Phase 2/6)와 함께 채운다.
