# src/java.base/share/native — 네이티브 메서드 구현 (C)

`share/classes`의 `native` 메서드를 C로 구현하는 곳. OpenJDK의
`src/java.base/share/native/libjava` 등에 대응.

JVM 코어(hotspot)가 `native` 메서드 호출을 만나면 여기 함수로 디스패치한다.
실제 I/O는 다시 `hotspot/os`(PAL)를 거쳐 호스트/커널 syscall로 내려간다.

초기 계약(Phase 2 "Hello"):

| Java 쪽 | C 구현이 할 일 |
|---|---|
| `java.io.PrintStream.printString(String)` | PAL write로 문자열 출력 |
| `java.lang.Object.hashCode()` | 객체 식별 해시 |
| `java.lang.System.arraycopy(...)` | 배열 구간 복사 (Phase 6) |
