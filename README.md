# MeshyBridge

언리얼 엔진 에디터에서 이미지 한 장으로 3D 모델(GLB)을 생성하는 에디터 플러그인입니다.
**TripoSR**, **Tripo3D**, **Meshy AI** 세 가지 백엔드를 하나의 도킹 패널에서 지원합니다.

<br>

### 주요 기능

- **이미지 → 3D 변환** - PNG/JPG 이미지 한 장으로 GLB 메시 자동 생성
- **3가지 AI 백엔드** - TripoSR(fal.ai), Tripo3D, Meshy AI 탭 전환
- **자동 임포트** - 생성 완료 시 GLB를 `/Game/MeshyBridge/` 경로로 자동 임포트
- **실시간 진행률** - 상태 텍스트와 프로그레스 바로 생성 단계 실시간 표시
- **도킹 패널** - `Window` 메뉴에서 열 수 있는 네이티브 언리얼 에디터 탭

<br>

### 지원 백엔드

| 백엔드 | API 엔드포인트 | 요금 | 무료 플랜 | API 키 발급 |
|--------|--------------|------|----------|------------|
| **TripoSR** | `queue.fal.run/fal-ai/triposr` | ~$0.07/회 | ❓ | [fal.ai/dashboard/keys](https://fal.ai/dashboard/keys) |
| **Tripo3D** | `api.tripo3d.ai/v2/openapi` | 일일 무료 | ✅ | [platform.tripo3d.ai/api-keys](https://platform.tripo3d.ai/api-keys) |
| **Meshy AI** | `api.meshy.ai/v2/image-to-3d` | Pro 플랜 필요 | ❌ | [meshy.ai](https://www.meshy.ai) |

> **Tripo3D 무료 티어 주의:** 생성된 모델은 공개 라이선스로 배포됩니다. 상업적 사용은 유료 플랜이 필요합니다.

<br>

### 요구 사항

- 언리얼 엔진 **5.x**
- 다음 플러그인이 활성화되어 있어야 합니다:
  - `GLTFExporter` — GLB 임포트 지원
  - `HTTP` / `Json` / `JsonUtilities` — API 통신

<br>

### 설치

1. `MeshyBridge` 폴더를 프로젝트의 `Plugins/` 디렉토리에 복사합니다.

```
Plugins/
└── MeshyBridge/
    ├── Binaries/
    ├── Intermediate/
    ├── Resources/
    ├── Source/
    │   └── MeshyBridge/
    │       ├── MeshyBridge.Build.cs
    │       ├── Public/
    │       └── Private/
    ├── .gitignore
    ├── MeshyBridge.uplugin
    └── README.md
```

2. `.uproject` 파일을 우클릭하여 **Generate Visual Studio project files** 실행

3. 프로젝트를 빌드하고 에디터를 실행합니다.

4. 에디터 메뉴에서 **Window → Meshy Bridge** 를 클릭해 패널을 열면 됩니다.

<br>

### 사용 방법

**1. 패널 열기**<br>
![패널 열기](images/screenshot_panel.png)
- 에디터 상단 메뉴 **Window → Meshy Bridge** 클릭

**2. 백엔드 탭 선택**<br>
![백엔드 탭 선택](images/screenshot_backend1.png)
![백엔드 탭 선택](images/screenshot_backend2.png)
![백엔드 탭 선택](images/screenshot_backend3.png)
- `TripoSR` / `Tripo3D` / `Meshy AI` 중 하나 선택

**3. API 키 입력**<br>
- 해당 서비스에서 발급받은 API 키를 입력 (입력 필드는 비밀번호 마스킹 처리됨)

**4. 옵션 설정** *(백엔드별)*<br>
| 백엔드 | 옵션 |
|--------|------|
| TripoSR | 배경 제거(Remove Background), 메시 해상도 선택 (128 Fast / 256 Default / 512 High) |
| Tripo3D | 별도 옵션 없음 (이미지를 multipart로 업로드 후 자동 처리) |
| Meshy AI | 아트 스타일 선택 (Realistic / Cartoon / Low-poly), 네거티브 프롬프트 입력 |

**5. 이미지 선택**<br>
- `Select Image` 버튼 클릭 → PNG 또는 JPG 파일 선택

**6. Generate 클릭**<br>
![생성 클릭](images/screenshot_generate1.png)
![생성 클릭](images/screenshot_generate2.png)
![생성 클릭](images/screenshot_generate3.png)
- 버튼을 클릭하면 업로드 → 생성 → 폴링 → 다운로드 → 임포트 순서로 자동 진행
- 상태 표시줄과 프로그레스 바로 각 단계 확인 가능

**7. 결과 확인**<br>
![결과 확인](images/screenshot_result1.png)
![결과 확인](images/screenshot_result2.png)
- 완료 후 생성된 GLB 파일이 콘텐츠 브라우저의 `/Game/MeshyBridge/` 경로에 자동 임포트됩니다.
- 파일명 형식: `{백엔드}_{YYYYMMDD_HHMMSS}.glb`

<br>

### 프로젝트 구조

```
MeshyBridge/
├── MeshyBridge.Build.cs          # 모듈 빌드 의존성
├── Public/
│   ├── MeshyBridgeModule.h       # 모듈 진입점 (Window 메뉴 탭 등록)
│   ├── BridgeDelegates.h         # 비동기 델리게이트 정의
│   │                             #   FOn3DComplete / FOn3DFailed / FOn3DProgress
│   ├── SMeshyBridgeWidget.h      # 메인 Slate UI 위젯
│   ├── MeshyHandler.h            # Meshy AI API 핸들러
│   ├── Tripo3DHandler.h          # Tripo3D API 핸들러
│   └── TripoSRHandler.h          # TripoSR (fal.ai) API 핸들러
└── Private/
    ├── MeshyBridgeModule.cpp     # 모듈 등록 및 탭 스포너
    ├── SMeshyBridgeWidget.cpp    # UI 빌드, 탭 전환, 콜백, GLB 임포트 처리
    ├── MeshyHandler.cpp          # Meshy API 통신 및 폴링 로직
    ├── Tripo3DHandler.cpp        # Tripo3D multipart 업로드 및 폴링 로직
    ├── TripoSRHandler.cpp        # TripoSR 제출 및 폴링 로직
    └── BridgeUtil.h              # 공통 유틸 (HTTP 요청 생성, Base64, 파일 저장)
```

<br>

### 오류 대응

| 오류 메시지 | 원인 및 해결 방법 |
|------------|-----------------|
| `403 - Balance exhausted` | fal.ai 크레딧 부족 → [fal.ai/dashboard/billing](https://fal.ai/dashboard/billing) 에서 충전 |
| `Meshy API key is empty` | Meshy 탭에 API 키가 입력되지 않음 |
| `Cannot read image file` | 이미지 경로가 잘못되었거나 파일이 존재하지 않음 |
| `Task FAILED / EXPIRED` | AI 서버 측 오류 — 잠시 후 다시 시도 |
| `Network error` | 인터넷 연결 또는 API 서버 상태 확인 |

<br>

### 라이선스

MIT License — 자유롭게 사용, 수정, 배포할 수 있습니다.
