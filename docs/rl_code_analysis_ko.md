# Spot Mini Mini 강화학습 코드 분석

이 문서는 `spot_mini_mini` 저장소에서 강화학습이 실제로 어떻게 구현되어 있고, 어떤 방식으로 사용되는지를 소스 코드 기준으로 분석한 문서다.

분석 기준:
- 현재 저장소에서 실제로 바로 실행 가능한 주 경로는 `ARS` 기반 학습/평가다.
- `SAC`, `TD3` 관련 코드는 남아 있지만, 경로명과 스크립트 배치상 실험용 또는 이전 시도에 가깝다.
- 따라서 본 문서는 먼저 현재 주력 경로를 자세히 설명하고, 마지막에 레거시 RL 코드도 따로 정리한다.

---

## 1. 한 줄 요약

이 레포의 핵심 강화학습 구조는 다음과 같다.

1. 사람이 설계한 보행기(`BezierStepper` + `BezierGait`)가 기본 보행 궤적을 만든다.
2. RL 정책은 로봇을 처음부터 직접 걷게 만드는 대신, 그 기본 보행 궤적에 작은 residual을 더한다.
3. residual이 반영된 발끝 목표 좌표를 IK로 관절각으로 바꾼 뒤 PyBullet에 적용한다.
4. 학습 알고리즘은 딥 신경망이 아니라 `ARS(Augmented Random Search)` 기반의 선형 정책이다.

즉, 이 프로젝트는 "엔드투엔드 locomotion을 새로 학습"하는 구조보다, "사람이 설계한 gait 위에 RL 보정값을 얹는 구조"에 훨씬 가깝다.

---

## 2. RL 관련 핵심 파일 맵

### 현재 주력 경로

- `spot_bullet/src/spot_ars.py`
  - ARS 학습 진입점
- `spot_bullet/src/spot_ars_eval.py`
  - 저장된 ARS 정책 평가 진입점
- `spot_bullet/src/ars_lib/ars.py`
  - ARS 알고리즘 구현
- `spotmicro/GymEnvs/spot_bezier_env.py`
  - 현재 RL에 쓰이는 실제 환경
- `spotmicro/spot_gym_env.py`
  - `spotBezierEnv`의 부모 환경
- `spotmicro/spot.py`
  - 로봇 상태, 관측, 모터 제어, 접촉 정보
- `spotmicro/OpenLoopSM/SpotOL.py`
  - 기본 보행 파라미터 생성기 (`BezierStepper`)
- `spotmicro/GaitGenerator/Bezier.py`
  - 보행 궤적 생성기 (`BezierGait`)
- `spotmicro/spot_env_randomizer.py`
  - domain randomization

### 레거시 경로

- `spot_bullet/src/old_training_scripts/spot_sac.py`
- `spot_bullet/src/sac_lib/*`
- `spot_bullet/src/td3_lib/*`
- `spot_bullet/src/old_eval_scripts/*`

---

## 3. 전체 구조

현재 주력 경로의 데이터 흐름은 아래와 같다.

```text
BezierStepper
  -> 기본 보행 명령 생성
  -> StepLength, StepVelocity, LateralFraction, YawRate, ClearanceHeight, PenetrationDepth

BezierGait
  -> 위 명령을 이용해 각 다리의 발끝 기준 궤적 생성

ARS 정책
  -> 관측(state)을 받아 14차원 action 출력
  -> action은 직접 모터 각도가 아니라 gait residual

Residual 적용
  -> clearance height 수정
  -> body height 수정
  -> 각 다리 발끝 XYZ residual 추가

SpotModel.IK
  -> 발끝 목표 좌표를 12개 관절각으로 변환

spotBezierEnv.step()
  -> 실제 PyBullet에 적용되는 것은 정책 action이 아니라 IK 결과 joint angle

Reward 계산
  -> 전진, 자세 안정성, drift, 에너지 등을 조합

ARS 업데이트
  -> 선형 정책 파라미터 theta를 랜덤 방향 탐색으로 갱신
```

핵심 포인트는 `policy -> motor`가 아니라 `policy -> gait residual -> IK -> motor`라는 점이다.

---

## 4. 현재 주력 환경: `spotBezierEnv`

### 4.1 상속 구조

`spotBezierEnv`는 `spotGymEnv`를 상속한다.

- `spotGymEnv`
  - 기본 PyBullet 환경
  - reset, render, termination, 기본 reward 구조 포함
- `spotBezierEnv`
  - action space를 14차원 residual action으로 재정의
  - `step()`에서 action을 직접 쓰지 않고, 외부에서 넘긴 IK 결과 joint angle을 사용
  - reward도 별도로 override

핵심 위치:
- `spotmicro/spot_gym_env.py`
- `spotmicro/GymEnvs/spot_bezier_env.py`

### 4.2 action space

`spotBezierEnv.__init__()`에서 action space는 `action_dim=14`로 정의된다.

코드상 의미:

- 0: clearance height modulation
- 1: body height modulation
- 2~4: FL 발끝 residual XYZ
- 5~7: FR 발끝 residual XYZ
- 8~10: BL 발끝 residual XYZ
- 11~13: BR 발끝 residual XYZ

즉:

```text
14 = 1(clearance) + 1(body height) + 12(4개 발 x 3축 residual)
```

중요:
- 이 action은 모터 명령이 아니다.
- IK 이전의 residual gait 조정값이다.

### 4.3 step 함수의 실제 동작

`spotBezierEnv.step(action)`은 일반적인 Gym 환경처럼 `action`을 바로 쓰지 않는다.

오히려 아래처럼 동작한다.

1. `action = self.ja`로 덮어쓴다.
2. `self.ja`는 바로 직전에 외부에서 `pass_joint_angles()`로 주입된 12개 관절각이다.
3. 그 12개 관절각을 PyBullet 로봇에 적용한다.

즉, 실제 제어 경로는:

```text
policy action
-> residual 적용
-> IK 계산
-> env.pass_joint_angles(joint_angles)
-> env.step(action)
-> step 내부에서는 self.ja 사용
```

이 구조는 이 레포의 RL 해석에서 가장 중요한 특징이다.

장점:
- 정책이 직접 12개 모터를 모두 제어하지 않아도 된다.
- 사람이 설계한 gait 구조를 유지한 채 미세 보정만 학습한다.

단점:
- Gym 인터페이스 관점에서는 `step(action)`의 의미가 직관적이지 않다.
- `pass_joint_angles()`를 호출하지 않으면 환경이 제대로 동작하지 않는 강한 결합 구조다.

---

## 5. 관측(state) 설계

관측은 `spot.py`의 `GetObservation()`에서 만들어진다.

### 5.1 관측 벡터 구성

기본 구성:

- 0: roll
- 1: pitch
- 2: angular velocity x
- 3: angular velocity y
- 4: angular velocity z
- 5: linear acceleration x
- 6: linear acceleration y
- 7: linear acceleration z
- 8: FL leg phase
- 9: FR leg phase
- 10: BL leg phase
- 11: BR leg phase

`contacts=True`면 추가:

- 12: FL contact
- 13: FR contact
- 14: BL contact
- 15: BR contact

따라서 현재 기본 설정에서는 observation dimension이 보통 16이다.

### 5.2 왜 이런 관측을 쓰는가

이 환경은 모터 각도, 속도, 토크 같은 full-state 대신 IMU 유사 정보 + gait phase + contact 중심으로 관측을 줄였다.

의도는 코드 주석에도 드러난다.

- 실제 하드웨어에서 얻기 쉬운 신호를 중심으로 쓰려는 방향
- sparse observation이 더 잘 될 것이라는 가정
- reward에는 숨겨진 velocity term이 있지만, 그것을 observation에 직접 넣지는 않음

즉, 정책은 "완전 상태 기반 low-level 제어기"가 아니라, 비교적 제한된 sensing으로 gait modulation을 학습하는 구조다.

### 5.3 observation의 의미

이 관측은 크게 세 덩어리다.

1. 자세/관성 신호
   - roll, pitch, gyro, acceleration
2. gait 문맥
   - 각 다리의 phase
3. 접촉 문맥
   - 각 발의 지면 접촉 여부

이 설계 때문에 정책은 "지금 어느 다리가 swing/stance 중인지"를 알고 residual을 줄 수 있다.

---

## 6. 기본 gait 생성기

이 레포는 RL 정책만으로 locomotion을 만들지 않는다. 먼저 전통적인 보행기부터 만든다.

### 6.1 `BezierStepper`

`spotmicro/OpenLoopSM/SpotOL.py`의 `BezierStepper`는 다음 값을 관리한다.

- `StepLength`
- `LateralFraction`
- `YawRate`
- `StepVelocity`
- `ClearanceHeight`
- `PenetrationDepth`

`StateMachine()`은 이 값들을 시간에 따라 바꾸는 함수다.

원래 의도:
- Forward/Backward
- Lateral
- Rotation
- Combined

같은 상태를 오가며 명령을 바꾸도록 설계되어 있다.

하지만 중요한 구현 포인트가 있다.

#### 현재 주력 경로에서의 실제 사용

`spot_ars.py`, `spot_ars_eval.py`는 `BezierStepper(dt=env._time_step)`로 생성한다.

`BezierStepper`의 기본 `mode`는 `FWD`다.

그런데 `StateMachine()` 내부에서 실제로 상태 전환 로직이 실행되는 조건은 `mode is ALL`일 때뿐이다.

즉, 현재 주력 ARS 경로에서는:

- random command curriculum이 활성화되지 않는다.
- 보행 파라미터가 기본값 근처에 고정된 상태로 사용된다.

코드 주석은 "robust RL on top of OL gait"를 말하지만, 현재 main path는 그 의도를 완전히 구현한 상태는 아니다.

### 6.2 `BezierGait`

`spotmicro/GaitGenerator/Bezier.py`의 `BezierGait`는 발끝 궤적을 만든다.

핵심 특징:

- stance와 swing을 분리
- swing은 12-point Bezier curve
- stance는 sinusoidal trajectory
- 각 다리 phase lag를 사용해 보행 주기 구성
- 접촉 정보(`contacts`)를 사용해 touchdown 타이밍 보정 시도

`GenerateTrajectory()`는 다음 입력을 받는다.

- `L`
- `LateralFraction`
- `YawRate`
- `vel`
- `clearance_height`
- `penetration_depth`
- `contacts`

출력은 각 다리 발끝 목표 위치 `T_bf`다.

이 값이 이후 IK로 넘어간다.

---

## 7. RL action이 실제로 쓰이는 방식

현재 주력 RL 경로의 핵심은 `ARSAgent.deployTG()`다.

정책의 action이 사용되는 방식은 다음과 같다.

### 7.1 정책 출력

정책은 14차원 벡터를 출력한다.

이 출력은 먼저:

- `tanh`
- exponential moving average filtering

를 거친다.

필터 식:

```text
filtered = alpha * old_action + (1 - alpha) * current_action
alpha = 0.7
```

즉, action을 급격하게 바꾸지 않도록 저역통과 필터 역할을 한다.

### 7.2 scaling

정책 출력은 그대로 쓰이지 않고 스케일된다.

- clearance height modulation: `0.05`
- body height modulation: `0.05`
- 발끝 residual XYZ: `0.015`

의미:
- RL이 궤적 전체를 새로 만들지는 못한다.
- 기본 gait 위에 상대적으로 작은 residual만 줄 수 있다.

### 7.3 실제 반영 방식

정책 출력 적용 순서는 다음과 같다.

1. `action[0]`
   - `ClearanceHeight += action[0] * 0.05`
2. `action[1]`
   - `pos[2] += abs(action[1]) * 0.05`
   - body height를 올리는 방향으로만 쓰인다
3. `action[2:]`
   - 각 발의 XYZ residual로 사용

구체적으로:

- `action[2:5]`: FL XYZ
- `action[5:8]`: FR XYZ
- `action[8:11]`: BL XYZ
- `action[11:14]`: BR XYZ

그 후:

1. `BezierGait.GenerateTrajectory()`로 baseline foot path 생성
2. 각 발끝 좌표에 residual 추가
3. `SpotModel.IK()`로 12개 관절각 계산
4. 환경에 관절각 전달

즉 RL은 baseline gait를 깨지 않고, foot placement와 body height를 조정하는 보조 제어기다.

### 7.4 startup 구간

`deployTG()`에서는 첫 20 timestep 동안 baseline gait만 쓰고 action을 강제로 0으로 둔다.

의도:
- 초기 동작 안정화
- 처음부터 residual이 커서 넘어지는 것을 줄이기 위한 장치

---

## 8. 보상 함수

### 8.1 어떤 reward가 실제로 쓰이나

현재 학습/평가 경로는 `spotBezierEnv._reward()`를 사용한다.

즉, `spotGymEnv._reward()`는 부모 클래스에 남아 있지만 현재 주력 RL에서는 override된 reward가 실제 적용된다.

### 8.2 구성 요소

`spotBezierEnv._reward()`의 reward 구성:

- `forward_reward`
- `rot_reward`
- `energy_reward`
- `drift_reward`
- `shake_reward`
- `rp_reward`
- `rate_reward`

현재 기본 weight:

- `distance_weight = 1.0`
- `rotation_weight = 0.0`
- `energy_weight = 0.0`
- `shake_weight = 0.0`
- `drift_weight = 0.0`
- `rp_weight = 10.0`
- `rate_weight = 0.03`

결과적으로 현재 기본 reward는 거의 아래 두 가지가 지배한다.

1. 전진
2. roll/pitch 안정화

보상 식을 해석하면 대략:

```text
reward
= 1.0 * forward_reward
+ 10.0 * rp_reward
+ 0.03 * rate_reward
```

나머지 항은 기본 weight가 0이라 사실상 비활성이다.

### 8.3 각 항의 의미

#### `forward_reward`

```text
pos[0] - self.prev_pos[0]
```

의도는 x축 전진량 보상이다.

하지만 현재 구현에는 중요한 특징이 있다.

- `self.prev_pos`는 초기화는 되지만 reward 계산 후 갱신되지 않는다.
- 따라서 실제로는 "직전 step 대비 전진량"이 아니라 "원점 대비 현재 x 위치"가 누적적으로 보상된다.

이 때문에 reward 형태가 일반적인 per-step incremental progress와 다르다.

#### `rp_reward`

```text
-(abs(roll) + abs(pitch))
```

자세가 수평일수록 유리하다.

#### `rate_reward`

```text
-(abs(gyro_x) + abs(gyro_y))
```

몸체 각속도 x, y를 줄이는 방향이다.

#### `drift_reward`

```text
-abs(pos[1])
```

측면 드리프트 억제 항이지만 기본 weight가 0이다.

#### `energy_reward`

```text
-|tau dot qdot| * dt
```

에너지 소비 패널티지만 기본 weight가 0이다.

#### `rot_reward`

현재 active reward에서는 사실상 `0.0`으로 고정된다.

즉:
- turning task를 reward에서 적극적으로 학습시키는 구조는 아니다.
- yaw 보정은 reward보다 외부 보정 로직에 더 의존한다.

### 8.4 yaw는 어떻게 처리하나

RL이 yaw를 직접 학습하는 대신, `deployTG()` 내부에서:

```text
YawRate += -yaw * P_yaw
P_yaw = 5.0
```

형태의 자동 yaw correction을 추가한다.

즉:
- RL이 yaw stability를 학습해서 해결하는 구조가 아니다.
- baseline controller 바깥에서 P 제어로 보정한다.

---

## 9. 종료 조건

종료 조건은 부모 환경 `spotGymEnv`에서 처리한다.

기본 종료 조건:

- 넘어짐(`is_fallen()`)
- distance limit 초과

넘어짐 판정은:

- base up vector가 충분히 위를 향하지 않으면 종료

즉, roll/pitch가 크게 망가지면 에피소드가 끝난다.

---

## 10. Domain Randomization

`spotmicro/spot_env_randomizer.py`는 reset 시마다 물리 파라미터를 랜덤화한다.

랜덤화 항목:

- base mass
- leg masses
- battery voltage
- motor viscous damping
- foot friction

추가로 환경에서 `height_field=True`라면:

- reset 시마다 terrain도 갱신된다

의도:

- 시뮬레이터 편향 감소
- 모델 강건성 향상
- 실기 전이 가능성 개선

현재 학습 스크립트 `spot_ars.py`는 기본적으로 randomizer를 켠다.

---

## 11. ARS 알고리즘 구현

### 11.1 정책 표현

이 레포의 주력 정책은 신경망이 아니다.

`ars.py`의 `Policy`는 단순 선형 정책이다.

```text
action = theta dot state
```

여기서:

- `theta` shape = `(action_dim, state_dim)`
- 초기값은 전부 0

즉, policy는 다층 퍼셉트론이 아니라 선형 mapping이다.

### 11.2 탐색 방식

ARS는 policy parameter `theta`에 대해 랜덤 perturbation `delta`를 샘플링한다.

각 delta마다 두 rollout을 수행한다.

- `theta + noise * delta`
- `theta - noise * delta`

그 결과 reward 차이로 update 방향을 정한다.

### 11.3 update

정책 업데이트는:

```text
theta += lr / (N * std_rewards) * sum((r_pos - r_neg) * delta)
```

형태다.

즉:
- reward 차이가 큰 perturbation 방향을 더 강하게 반영
- reward 표준편차로 scale

### 11.4 state normalization

`Normalizer`는 running mean/variance 기반 정규화를 한다.

흐름:

1. 새 state 관측
2. mean, variance 갱신
3. `(state - mean) / std`로 normalize

이 정규화는 선형 정책에서 특히 중요하다.

이유:
- 입력 스케일이 다르면 선형 정책이 특정 feature에 과도하게 민감해질 수 있기 때문이다.

### 11.5 병렬 학습

`spot_ars.py`는 `multiprocessing`으로 worker를 여러 개 띄운다.

기본값:

- `num_deltas = 16`

즉 대략:

- 16개 perturbation
- positive rollout 16개
- negative rollout 16개

를 worker 기반으로 병렬 수행한다.

`ParallelWorker`는 pipe로 명령을 받고 rollout reward를 반환한다.

---

## 12. 현재 주력 학습 루프

주 스크립트는 `spot_bullet/src/spot_ars.py`다.

학습 흐름:

1. `spotBezierEnv` 생성
2. `Normalizer`, `Policy`, `ARSAgent` 생성
3. `BezierStepper`, `BezierGait`, `SpotModel` 연결
4. worker process 생성
5. `agent.train_parallel(parentPipes)` 반복
6. reward 기록
7. 일정 주기마다 policy 저장

저장 경로:

- 접촉 sensing 사용 시: `spot_bullet/models/contact`
- 비사용 시: `spot_bullet/models/no_contact`

결과 기록:

- `spot_bullet/results/*.npy`

### 12.1 `deployTG()`가 실제 rollout 핵심

현재 ARS 학습에서 중요한 rollout 함수는 `deployTG()`다.

왜냐하면:
- 일반 `deploy()`는 action을 env.step에 직접 넣는 일반형 경로
- 현재 주력 Spot gait residual 학습은 `deployTG()` 경로를 사용

`deployTG()`는 매 timestep마다 아래 순서를 따른다.

1. baseline gait parameter 읽기
2. 관측 수집
3. state normalize
4. 선형 정책으로 14차원 residual 생성
5. action smoothing + scaling
6. baseline foot trajectory 생성
7. residual foot displacement 적용
8. IK로 joint angle 생성
9. joint angle를 env에 전달
10. step 실행 후 reward 누적

즉 이 함수가 사실상 "RL residual locomotion controller"의 본체다.

---

## 13. 평가 루프

`spot_bullet/src/spot_ars_eval.py`는 저장된 policy를 로드해 `deployTG()`를 반복 실행한다.

특징:

- `-a <번호>`로 policy 로드
- `-gui`를 주면 사용자가 GUI 슬라이더로 gait parameter를 조정 가능
- 정책 출력 또는 실제 scaled action을 plotting/save 가능

즉 평가 스크립트는 단순히 "저장된 정책 실행"뿐 아니라,

- residual action 시각화
- baseline gait와 RL modulation의 상호작용 확인

용도로도 쓰인다.

---

## 14. 부모 환경 `spotGymEnv`는 어떤 역할인가

`spotGymEnv`는 현재 active path의 부모 클래스지만, 그 자체도 일반 locomotion 환경 구조를 가지고 있다.

포함된 기능:

- PyBullet client 생성
- reset / render / termination
- 기본 action/observation space
- 보다 일반적인 velocity-tracking reward
- height field terrain 관리

하지만 현재 main Spot RL에서는 중요한 두 가지가 override된다.

1. action space
   - 부모는 12 motor command 기준
   - 자식은 14 residual action 기준
2. reward
   - 부모는 desired velocity / desired rate 추종형 reward
   - 자식은 simpler forward + posture 중심 reward

즉 코드 구조상 부모 환경은 일반 locomotion env이고, 실제 main 학습은 그 위에 residual gait RL 레이어를 얹은 형태다.

---

## 15. 레거시 RL 코드: SAC / TD3

### 15.1 SAC

`old_training_scripts/spot_sac.py`는 SAC 기반 실험 코드다.

특징:

- PyTorch 기반
- replay buffer 사용
- `SoftActorCritic`, `PolicyNetwork` 등 사용
- action은 residual gait 파라미터로 적용

즉 SAC도 완전 end-to-end motor control이 아니라 residual gait 조정 구조를 공유한다.

다만:

- 파일 위치가 `old_training_scripts`
- 현재 README/실행 동선에서도 주력으로 안내되지 않음

따라서 현재 저장소 관점에서는 "남아 있는 실험 코드"에 더 가깝다.

### 15.2 TD3

`td3_lib/td3.py`는 일반적인 TD3 구현을 담고 있다.

포함 요소:

- Actor
- Twin Critic
- ReplayBuffer
- TD3Agent

하지만 현재 Spot 주력 경로와 직접 연결된 메인 스크립트가 전면에 드러나 있지는 않다.

즉:
- 라이브러리 구현은 남아 있음
- 현재 저장소 주력 문맥은 아님

---

## 16. 코드 분석으로 보이는 핵심 설계 의도

이 레포의 강화학습은 다음 철학 위에 서 있다.

### 16.1 gait를 버리지 않는다

처음부터 motor-level locomotion을 학습하지 않는다.

대신:

- 사람이 만든 보행 궤적 생성기
- 접촉과 leg phase를 아는 gait structure
- IK 기반의 안정된 관절각 생성

을 유지한 채 RL은 residual만 학습한다.

이 구조는 sample efficiency와 안정성을 노린 설계로 볼 수 있다.

### 16.2 센서 제약을 의식한다

관측은 full-state가 아니라:

- roll/pitch
- gyro
- linear acceleration
- gait phase
- contact

중심이다.

즉, 실제 로봇 이식 가능성을 어느 정도 고려한 state design이다.

### 16.3 domain randomization을 적극 활용한다

물리 파라미터와 지형을 reset 때마다 바꾸는 방식은 sim-to-real 또는 robustness 목적이 강하다.

---

## 17. 코드상 중요한 주의점과 구현상 특이사항

여기부터는 단순 설명이 아니라, 실제 소스 분석에서 드러나는 중요한 구현 포인트들이다.

### 17.1 `spotBezierEnv.step()`는 action을 무시한다

이건 의도된 구조이기도 하지만, 일반 Gym 사용 경험과는 크게 다르다.

실제 step은 인자로 받은 action이 아니라 `self.ja`를 사용한다.

의미:

- 정책 출력은 env 바깥에서 gait residual로 해석되어야 한다.
- 이 환경은 독립적인 Gym env라기보다, gait/IK 파이프라인과 강하게 결합된 env다.

### 17.2 active reward는 생각보다 단순하다

부모 환경에는 velocity tracking 기반 reward가 있지만, 현재 주력 Spot RL은 그 reward를 override해서 더 단순한 전진 + 자세 안정성 reward를 쓴다.

즉:

- "desired velocity tracking locomotion"보다는
- "baseline gait를 유지하면서 더 멀리 안정적으로 전진"에 가깝다

### 17.3 `forward_reward`는 incremental progress가 아니다

`spotBezierEnv._reward()`에서는 `self.prev_pos`가 갱신되지 않는다.

그래서 현재 구현상 `forward_reward`는:

- 직전 step 대비 전진량이 아니라
- 원점 대비 현재 x 위치

에 가까운 형태가 된다.

이건 reward shaping 관점에서 중요한 차이다.

### 17.4 contact는 "정규화하지 않겠다"는 의도와 실제 코드가 다르다

`deployTG()`에는 contact를 정규화하지 말아야 한다는 주석이 있다.

하지만 실제 코드는:

1. state 전체를 normalize
2. 그 뒤 `state[-4:]`를 contacts로 사용

한다.

즉:
- raw contact 0/1이 아니라
- 정규화된 값이 `BezierGait.GenerateTrajectory()`로 전달될 수 있다

가 된다.

이 함수는 `contacts[0] == 1` 같은 조건을 쓰므로, 현재 RL 경로에서는 contact gating이 의도대로 작동하지 않을 가능성이 크다.

### 17.5 random command curriculum은 코드 의도와 다르게 비활성 상태다

`BezierStepper`는 여러 motion mode를 오가며 명령을 바꾸도록 설계되어 있다.

하지만 main ARS 경로는 기본 `mode=FWD`로 객체를 만들고, `StateMachine()`은 `mode is ALL`일 때만 상태 전환을 수행한다.

즉 현재 기본 학습 경로는:

- forward command randomization
- lateral/rotation/combined curriculum

을 실제로 충분히 쓰지 않는다.

### 17.6 `reset()` 인자 사용 흔적에는 오래된 인터페이스 흔적이 있다

일부 코드에서는 `env.reset(desired_velocity, desired_rate)`처럼 호출하는데, 현재 `spot_gym_env.reset()` 시그니처는:

```text
reset(initial_motor_angles=None, reset_duration=1.0, desired_velocity=None, desired_rate=None)
```

다.

즉 일부 호출은 인자 위치가 현재 시그니처와 맞지 않는다.

다행히 현재 주력 `deployTG()` 경로는 그냥 `env.reset()`를 써서 크게 문제를 피하지만, 일반형 `deploy()` 경로나 오래된 코드들은 인터페이스 이력의 흔적이 남아 있다.

### 17.7 active action 설명과 실제 코드 사이에 약간의 불일치가 있다

예를 들어 `spotBezierEnv.__init__()` 근처 주석은 `Residuals + Clearance Height + Penetration Depth`라고 적혀 있지만, 실제 14차원 action은 body height를 포함하고 penetration depth는 직접 조정하지 않는다.

즉:

- 문서/주석
- 현재 실행 코드

가 완전히 일치하지는 않는다.

---

## 18. 실제로 이 레포에서 RL을 어떻게 "사용"하고 있는가

정리하면 이 레포의 RL 사용 방식은 다음과 같다.

### 학습

- `python spot_bullet/src/spot_ars.py`
- PyBullet 시뮬레이션에서 baseline gait 위 residual 보정 학습
- ARS로 policy 파라미터 갱신
- policy는 `spot_bullet/models/contact` 또는 `no_contact`에 저장

### 평가

- `python spot_bullet/src/spot_ars_eval.py -a 149`
- 저장된 residual policy 로드
- baseline gait에 policy modulation을 얹어 실행
- 필요하면 GUI로 gait parameter를 사람이 직접 바꿔 보면서 평가

즉 이 프로젝트에서 RL은 "걷기 자체를 처음부터 창조하는 것"보다는, "이미 걷는 gait를 더 안정적이고 적응적으로 만드는 보정기" 역할로 쓰인다.

---

## 19. 결론

이 저장소의 강화학습 구현은 전형적인 deep RL locomotion 코드와 결이 다르다.

핵심 특징:

- main algorithm은 `ARS`
- policy는 선형
- action은 motor command가 아니라 gait residual
- baseline locomotion은 `Bezier` gait + IK가 담당
- RL은 residual modulation 담당
- sparse observation과 domain randomization을 사용

즉 이 코드는 "전통 제어 + gait generator + RL residual learning"의 혼합형 구조다.

강점:

- 비교적 안정적
- sample-efficient한 방향
- sim-to-real을 의식한 설계

한계 또는 주의점:

- 코드 주석과 현재 main path가 일부 어긋남
- reward/contacts/reset 인터페이스에 오래된 흔적이 남아 있음
- random command curriculum이 현재 기본 경로에서는 충분히 활성화되지 않음

그래도 저장소의 철학은 분명하다.

```text
Open-loop gait를 기반으로,
RL은 그 gait를 미세하게 수정하는 residual controller로 사용한다.
```

이 한 문장이 이 레포의 강화학습 설계를 가장 잘 설명한다.
