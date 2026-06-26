# test — 테스트

단계별 검증용 `.java` 샘플과 기대 출력. OpenJDK의 `test/` 에 대응.

- Phase 1: 파싱 대상 `.class`
- Phase 2: `Hello`, 산술 루프
- Phase 3~: 다형성, 예외, 컬렉션 ...
- jdk.compiler: 같은 `.java`를 실제 javac와 우리 컴파일러로 컴파일해 결과 비교(차등 테스트)

샘플은 각 Phase 작업 시 추가한다.
