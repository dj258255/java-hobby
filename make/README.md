# make — 빌드 시스템

전체 빌드를 묶는 자리. OpenJDK의 `make/` 에 대응.

계획:
- hotspot(C) 컴파일 -> `jvm` 실행 파일
- java.base 서브셋(.java)을 javac로 `.class` 컴파일
- jdk.compiler(C) 컴파일 -> `javac` 실행 파일

초기엔 최상위 `Makefile` 하나로 시작하고, 커지면 모듈별로 분리한다.
빌드 스크립트는 코드 시작(Phase 0) 때 추가한다.
