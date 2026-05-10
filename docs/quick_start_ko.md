# Spot Mini Mini Quick Start (`conda`)

가장 빠르게 설치하고 PyBullet 예제를 실행하는 최소 절차입니다.

## 1. 저장소 준비

```bash
git clone https://github.com/moribots/spot_mini_mini.git
cd spot_mini_mini
```

## 2. `conda` 환경 생성

```bash
conda create -n spotmini python=3.8 -y
conda activate spotmini
python -m pip install --upgrade pip setuptools wheel
```

## 3. 패키지 설치

```bash
pip install -r docs/requirements.txt
pip install matplotlib seaborn scipy
```

## 4. 기본 예제 실행

```bash
cd spot_bullet/src
python env_tester.py
```

PyBullet GUI 창이 뜨면 정상입니다.

## 5. 학습된 정책 실행

```bash
cd spot_bullet/src
python spot_ars_eval.py -a 149
```

## 6. 자주 쓰는 명령

```bash
python env_tester.py -hf
python env_tester.py -ay -ar
python spot_ars_eval.py -a 149 -hf
python spot_ars.py
```

## 7. 문제 생기면

- `ModuleNotFoundError`: `spot_bullet/src`에서 실행했는지 확인
- GUI가 안 뜸: 원격 서버/헤드리스 환경인지 확인
- 버전 충돌: 새 `conda` 환경에서 Python 3.8로 다시 시도

## 8. 상세 문서

상세 설치 가이드는 아래 문서를 참고하면 됩니다.

- `docs/conda_setup_ko.md`
