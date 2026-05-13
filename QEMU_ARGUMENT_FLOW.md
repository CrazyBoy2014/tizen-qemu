# QEMU 커맨드라인 인자 처리 흐름 설명

## 개요

QEMU 에뮬레이터가 커맨드라인 인자를 받아서 실행하는 전체 과정을 쉽게 설명합니다.

---

## 1. 실행 흐름 전체도

```
사용자 실행
    ↓
emulator.sh (스크립트)
    ↓
emulator-x86_64 (QEMU 바이너리)
    ↓
qemu_init() 함수 (system/vl.c)
    ↓
인자 파싱 및 설정
    ↓
QEMU VM 실행
```

---

## 2. 단계별 상세 설명

### 단계 1: 사용자가 명령어 실행

```bash
# 예시 1: 직접 인자 전달
./emulator.sh -m 1024 -smp 4 -enable-kvm

# 예시 2: 설정 파일 사용 (우리가 구현하려는 방식)
./emulator.sh --conf vm_launch.conf
```

### 단계 2: emulator.sh 스크립트 실행

`package/emulator.sh` 파일이 실행됩니다:

```bash
#!/bin/sh
# ... 환경 변수 설정 ...

# QEMU 바이너리 실행
"$EMULATOR_BIN_PATH/emulator-x86_64" "$@"
```

- `$@`: 사용자가 입력한 모든 인자를 QEMU 바이너리에 전달
- 예: `--conf vm_launch.conf` → `emulator-x86_64 --conf vm_launch.conf`

### 단계 3: QEMU 바이너리의 메인 함수 시작

`system/vl.c` 파일의 `qemu_init()` 함수가 실행됩니다:

```c
void qemu_init(int argc, char **argv)
{
    // argc: 인자 개수
    // argv: 인자 배열
    // argv[0] = "emulator-x86_64"
    // argv[1] = "--conf"
    // argv[2] = "vm_launch.conf"
}
```

### 단계 4: 인자 파싱 (Argument Parsing)

QEMU는 `lookup_opt()` 함수를 사용하여 인자를 하나씩 파싱합니다:

```c
// system/vl.c의 핵심 파싱 루프
optind = 1;
for(;;) {
    if (optind >= argc)
        break;
    
    if (argv[optind][0] != '-') {
        // '-'로 시작하지 않으면 디스크 이미지로 처리
        drive_add(IF_DEFAULT, 0, argv[optind++], HD_OPTS);
    } else {
        // '-'로 시작하면 옵션으로 처리
        const QEMUOption *popt;
        popt = lookup_opt(argc, argv, &optarg, &optind);
        
        switch(popt->index) {
            case QEMU_OPTION_m:        // -m (메모리)
                // 메모리 설정 처리
                break;
            case QEMU_OPTION_smp:      // -smp (CPU)
                // CPU 설정 처리
                break;
            case QEMU_OPTION_device:   // -device
                // 디바이스 추가 처리
                break;
            // ... 더 많은 옵션들
        }
    }
}
```

### 단계 5: 옵션 정의 테이블

모든 QEMU 옵션은 `qemu_options[]` 배열에 정의되어 있습니다:

```c
static const QEMUOption qemu_options[] = {
    { "h", 0, QEMU_OPTION_h, QEMU_ARCH_ALL },
    { "m", HAS_ARG, QEMU_OPTION_m, QEMU_ARCH_ALL },
    { "smp", HAS_ARG, QEMU_OPTION_smp, QEMU_ARCH_ALL },
    { "device", HAS_ARG, QEMU_OPTION_device, QEMU_ARCH_ALL },
    { "kernel", HAS_ARG, QEMU_OPTION_kernel, QEMU_ARCH_ALL },
    { "append", HAS_ARG, QEMU_OPTION_append, QEMU_ARCH_ALL },
    // ... 더 많은 옵션들
};
```

---

## 3. 실제 예시로 이해하기

### 예시 1: 간단한 QEMU 명령어

```bash
qemu-system-x86_64 -m 1024 -smp 4 -enable-kvm
```

**처리 과정:**

1. **`-m 1024` 파싱**
   - `lookup_opt()`가 `-m`을 찾음
   - `HAS_ARG` 플래그가 있으므로 다음 인자 `1024`를 읽음
   - `machine_opts_dict`에 저장: `{"memory": {"size": "1024M"}}`

2. **`-smp 4` 파싱**
   - `lookup_opt()`가 `-smp`를 찾음
   - 다음 인자 `4`를 읽음
   - `machine_opts_dict`에 저장: `{"smp": {"cpus": "4"}}`

3. **`-enable-kvm` 파싱**
   - `lookup_opt()`가 `-enable-kvm`을 찾음
   - `machine_opts_dict`에 저장: `{"accel": "kvm"}`

### 예시 2: 디바이스 추가

```bash
qemu-system-x86_64 -device virtio-blk-pci,drive=drive0
```

**처리 과정:**

1. **`-device` 옵션 파싱**
   - `lookup_opt()`가 `-device`를 찾음
   - 인자 `virtio-blk-pci,drive=drive0`를 읽음
   - `device_opts` 리스트에 추가
   - 나중에 `qemu_create_cli_devices()`에서 실제 디바이스 생성

---

## 4. 설정 파일 방식 (--conf 옵션)

우리가 구현하려는 방식입니다:

### vm_launch.conf 파일 내용

```ini
[[VARIABLES]]
ram=1024
process_num=4
kernel=/path/to/kernel

[[QEMU_OPTIONS]]
-m ${ram}
-smp ${process_num}
-kernel ${kernel}
-device virtio-blk-pci,drive=drive0
```

### 처리 과정

1. **emulator.sh가 설정 파일 파싱**
   ```bash
   # 설정 파일에서 변수 읽기
   VAR_ram=1024
   VAR_process_num=4
   VAR_kernel=/path/to/kernel
   
   # 변수 치환
   -m ${ram} → -m 1024
   -smp ${process_num} → -smp 4
   -kernel ${kernel} → -kernel /path/to/kernel
   ```

2. **QEMU 바이너리에 전달**
   ```bash
   emulator-x86_64 -m 1024 -smp 4 -kernel /path/to/kernel -device virtio-blk-pci,drive=drive0
   ```

3. **QEMU가 인자 파싱**
   - 각 옵션을 `lookup_opt()`로 파싱
   - 해당 설정을 내부 데이터 구조에 저장

---

## 5. QEMU 내부 데이터 구조

파싱된 옵션들은 다음과 같은 데이터 구조에 저장됩니다:

### machine_opts_dict (QDict)
머신 관련 옵션들:
```c
{
    "memory": {"size": "1024M"},
    "smp": {"cpus": "4"},
    "accel": "kvm",
    "kernel": "/path/to/kernel",
    "append": "console=ttyS0"
}
```

### device_opts (QTAILQ)
디바이스 옵션들:
```c
[
    {"driver": "virtio-blk-pci", "drive": "drive0"},
    {"driver": "virtio-net-pci", "netdev": "net0"}
]
```

### QemuOpts 리스트
기타 옵션들:
- `qemu_find_opts("drive")`: 드라이브 옵션
- `qemu_find_opts("netdev")`: 네트워크 옵션
- `qemu_find_opts("chardev")`: 캐릭터 디바이스 옵션

---

## 6. VM 초기화 순서

파싱된 옵션들을 사용하여 VM을 초기화합니다:

```c
void qemu_init(int argc, char **argv) {
    // 1. 인자 파싱
    // (위에서 설명한 과정)
    
    // 2. 머신 생성
    qemu_create_machine(machine_opts_dict);
    
    // 3. 디스플레이 설정
    qemu_setup_display();
    
    // 4. 백엔드 생성 (블록, 네트워크, 캐릭터 디바이스 등)
    qemu_create_early_backends();
    qemu_create_late_backends();
    
    // 5. 머신 옵션 적용
    qemu_apply_machine_options(machine_opts_dict);
    
    // 6. 가속기 설정 (KVM, TCG 등)
    configure_accelerators(argv[0]);
    
    // 7. 디바이스 생성
    qemu_create_cli_devices();
    
    // 8. 디스플레이 초기화
    qemu_init_displays();
    
    // 9. VM 실행 시작
    qmp_x_exit_preconfig(&error_fatal);
}
```

---

## 7. 요약

### 핵심 포인트

1. **인자 전달**: `emulator.sh` → `emulator-x86_64` → `qemu_init()`
2. **인자 파싱**: `lookup_opt()` 함수가 각 옵션을 식별
3. **옵션 저장**: 파싱된 옵션을 `machine_opts_dict`, `device_opts` 등에 저장
4. **VM 초기화**: 저장된 옵션들을 사용하여 머신, 디바이스, 백엔드 생성
5. **VM 실행**: 모든 설정이 완료되면 VM 실행

### 설정 파일 방식의 장점

1. **가독성**: 복잡한 명령어를 파일로 관리
2. **재사용성**: 동일한 설정을 여러 번 사용
3. **변수 치환**: `${variable}` 형태로 동적 값 사용 가능
4. **유지보수**: 설정 변경이 쉬움

### 우리의 구현 방식

```
vm_launch.conf (설정 파일)
    ↓
emulator.sh (파싱 및 변수 치환)
    ↓
emulator-x86_64 (QEMU 바이너리)
    ↓
qemu_init() (인자 파싱)
    ↓
VM 실행
```

---

## 8. 실제 사용 예시

### 직접 명령어 사용
```bash
./emulator.sh \
  -m 1024 \
  -smp 4 \
  -enable-kvm \
  -drive file=disk.img,if=virtio \
  -device virtio-net-pci,netdev=net0 \
  -netdev user,id=net0
```

### 설정 파일 사용
```bash
./emulator.sh --conf vm_launch.conf
```

두 방식 모두 동일한 결과를 내지만, 설정 파일 방식이 더 관리하기 쉽습니다!
