# Spot Mini Mini 설치 및 예제 실행 가이드 (`conda` 기준)

이 문서는 `spot_mini_mini` 저장소를 `conda` 환경에서 설치하고, PyBullet 예제를 실행하는 가장 간단한 경로를 정리한 가이드입니다.

주의:
- 이 프로젝트 문서는 오래되었고 일부 의존성 버전이 예전 기준입니다.
- `conda` 중심으로 진행할 경우, 우선 ROS/Gazebo 경로가 아니라 PyBullet 시뮬레이션 경로부터 확인하는 것이 안전합니다.
- 아래 절차는 시뮬레이터 예제 실행까지를 목표로 합니다.

## 1. 저장소 준비

```bash
git clone https://github.com/moribots/spot_mini_mini.git
cd spot_mini_mini
```

이미 저장소가 있다면 `cd spot_mini_mini`만 하면 됩니다.

## 2. `conda` 환경 생성

문서에 고정된 패키지 버전이 오래되어 있으므로 Python 3.8 환경을 권장합니다.

```bash
conda create -n spotmini python=3.8 -y
conda activate spotmini
python -m pip install --upgrade pip setuptools wheel
```

## 3. 패키지 설치

기본 requirements는 아래 3개입니다.

- `pybullet==2.6.4`
- `numpy==1.18.4`
- `gym==0.17.2`

하지만 실제 예제 스크립트는 추가로 `matplotlib`, `seaborn`, `scipy`도 사용합니다. 따라서 아래처럼 설치하는 쪽이 안전합니다.

```bash
pip install -r docs/requirements.txt
pip install matplotlib seaborn scipy
```

## 4. 첫 실행: PyBullet 테스트 환경

이 저장소의 가장 쉬운 확인 방법은 비조이스틱 테스트 환경 실행입니다.

중요:
- 실행 스크립트는 상대경로를 사용하므로, 반드시 `spot_bullet/src`로 이동해서 실행하는 편이 안전합니다.

```bash
cd spot_bullet/src
python env_tester.py
```

정상 동작하면 PyBullet GUI 창이 열리고, 슬라이더 기반으로 로봇 동작을 조절할 수 있습니다.

### 자주 쓰는 옵션

```bash
python env_tester.py -hf
python env_tester.py -ay -ar
python env_tester.py -r
```

옵션 설명:
- `-hf`, `--HeightField`: 울퉁불퉁한 지형 사용
- `-ay`, `--AutoYaw`: yaw 자동 보정
- `-ar`, `--AutoReset`: 넘어졌을 때 자동 리셋
- `-r`, `--DebugRack`: 공중 랙 위에서 디버그
- `-p`, `--DebugPath`: 발 경로 표시
- `-dr`, `--DontRandomize`: 환경 랜덤화 비활성화

## 5. 학습된 정책 평가 예제 실행

학습된 정책으로 로봇을 움직여 보고 싶다면 아래 스크립트를 사용합니다.

```bash
cd spot_bullet/src
python spot_ars_eval.py -a 149
```

설명:
- `-a 149`는 정책 번호 `149`를 불러옵니다.
- 저장소에는 여러 사전 학습 정책 파일이 포함되어 있어, 별도 학습 없이도 평가 예제를 돌려볼 수 있습니다.

### 자주 쓰는 옵션

```bash
python spot_ars_eval.py -a 149 -hf
python spot_ars_eval.py -a 149 -gui
python spot_ars_eval.py -a 149 -nr
```

옵션 설명:
- `-hf`, `--HeightField`: heightfield 지형 사용
- `-gui`, `--GUI`: GUI 입력 기반 제어 사용
- `-nr`, `--DontRender`: 렌더링 없이 실행
- `-r`, `--DebugRack`: 랙 위에서 디버그
- `-p`, `--DebugPath`: 발 경로 표시
- `-dr`, `--DontRandomize`: 랜덤화 비활성화

## 6. 직접 학습 실행

직접 정책을 학습하려면 아래를 실행합니다.

```bash
cd spot_bullet/src
python spot_ars.py
```

학습 결과는 `spot_bullet/models/` 아래에 저장됩니다.

## 7. 설치 확인용 최소 절차

빠르게 설치 성공 여부만 확인하려면 아래 순서만 따르면 됩니다.

```bash
conda create -n spotmini python=3.8 -y
conda activate spotmini
python -m pip install --upgrade pip setuptools wheel
pip install -r docs/requirements.txt
pip install matplotlib seaborn scipy
cd spot_bullet/src
python env_tester.py
```

## 8. 문제 생기면 먼저 확인할 것

### `ModuleNotFoundError`가 나는 경우

대부분 실행 위치 문제입니다. 아래처럼 `spot_bullet/src`에서 실행했는지 먼저 확인합니다.

```bash
cd spot_bullet/src
python env_tester.py
```

### GUI 창이 안 뜨는 경우

- 로컬 데스크톱 환경이 아닌 경우 PyBullet GUI가 뜨지 않을 수 있습니다.
- 원격 서버, WSL, 헤드리스 환경이면 디스플레이 설정 문제가 없는지 확인해야 합니다.

### 패키지 버전 충돌이 나는 경우

이 프로젝트는 최신 Python 생태계 기준으로 관리되는 저장소가 아니므로, Python 3.8 이하의 별도 환경에서 분리해 두는 편이 안전합니다.

## 9. 참고

- ROS Melodic, Gazebo 경로는 조이스틱 제어용 설정입니다.
- `conda` 기준으로 빠르게 시뮬레이터를 띄우는 목적이라면, 우선 PyBullet 예제부터 확인한 뒤 ROS 쪽을 보는 순서가 좋습니다.
