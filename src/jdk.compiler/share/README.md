# src/jdk.compiler/share — javac 구현 (C)

자작 Java 컴파일러의 소스. OpenJDK의 `src/jdk.compiler/share/classes`(Java로 작성)에
대응하지만, **우리는 C로 구현**한다(자기 호스팅 대신 C 선택).

예정 하위 구성 (jdk.compiler/ROADMAP.md의 Phase에 대응):

```
share/
├── lexer/     토큰화
├── parser/    AST 빌드
├── ast/       AST 노드 정의
├── sema/      심볼 테이블, 이름 해석, 타입 체크
└── codegen/   바이트코드 생성, constant pool, .class 직렬화
```

codegen이 만드는 `.class`는 hotspot의 `classfile` 파서와 **거울쌍**(같은 JVM Spec Ch.4).
코드는 아직 작성하지 않는다.
