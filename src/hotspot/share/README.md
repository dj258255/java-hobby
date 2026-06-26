# src/hotspot/share

플랫폼 독립적인 JVM 코어 (C). OS·CPU에 의존하지 않는 모든 로직이 여기 들어간다.

예정 하위 구성 (Phase 0~9에서 채움):

```
share/
├── classfile/   .class 파서 (constant pool, attributes)
├── runtime/     heap, frame, thread, method area
├── interp/      바이트코드 인터프리터 (opcode 디스패치)
├── oop/         객체 모델 (object/class/array layout, vtable)
├── gc/          mark-sweep
├── jit/         JIT (핫스팟·코드캐시·codegen, Phase 9)
└── native/      네이티브 메서드 디스패치 (실제 구현은 java.base/share/native)
```

OS 의존부는 여기 두지 않는다 — `../os/`(PAL)로 격리한다.
