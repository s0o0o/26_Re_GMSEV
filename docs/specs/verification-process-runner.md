# 검증 단계 실행기 #79

2026-11-22 / 사전 명세 / 구현 중 / main5aa9138.

목적: 네이티브/배치 자식의 실제 ExitCode를 기록하고 첫 실패 뒤 후속 단계와 PASS를 막는다. #77 임시 wrapper의 실패로그+외부0 최초원인은 확정하지 않는다.

범위: 기존 run-content-queue-checks.cmd 진입점은 유지하고 PowerShell ProcessStartInfo 실행기로 위임. 공통 단계 함수는 고정 파일/인자를 받고 작업 폴더·stdout/stderr 로그·JSON 결과를 소유한다. DB/제품UI/외부도구 설치 없음.

- AC-01: 성공0/배치실패7/네이티브음수(-1073740791) 실제 실행 fixture를 정확히 구분한다. cwd에 공백이 있어도 동작하고 stdout/stderr를 보존한다.
- AC-02: 첫 실패나 실행 파일 없음 이후 sentinel 단계를 실행하지 않고 최상위 exit1/명시 실패 요약. 성공할 때만 명시 PASS/exit0. 이전 결과를 최종 요약으로 오인하지 않도록 매실행 summary 초기화/단계별 exit 기록.
- AC-03: 62 회귀→별도 전투 backlog/negative oracle→관련17→클라2를 실제 실행. #78 공유 수신 경로 다른 모드도 재검증. 테스트 실행기의 fixture 검사는 별도 명령으로 실행한다.
- AC-03b(통합 실패로 추가): 기존 movePair ownMove/expect에도 남은128개 패킷 상한을3초 absolute deadline으로 교체한다. 원래 token/좌표·HP/씨앗 assertion은 유지한다. fixture-only 수정이며 제품 프로토콜은 바꾸지 않는다.
- AC-04: 현재 구조/AI/큐·이슈/main·안전정리/실측 미리보기. 프로세스 강제종료/앱 종료후 예약/실DB 권한 확대는 제외.

## 2026-11-22 실제 결과 / 검증 완료

AC-01/02: 별도 run-verification-runner.cmd exit0. 실제 batch7/native-1073740791/start오류의 signed exit·sentinel 미실행·상위 exit1/실패 메시지/PASS 부재 확인. 성공0/sentinel 실행/stdout+stderr/공백cwd/summary 재초기화 통과. workingDirectory 메타데이터 추가 후 fixture 재실행도 exit0.

AC-03/03b: 새 실행기 첫 통합은62 PASS 뒤 backlog4회차 기존 ownMove128 상한에서 실패했고 실제 exit1/failed summary/후속 중단을 확인했다. 실패 summary/log를 verification-attempt1-failed-summary.json/combat-move-limit-failed.log로 보존. expect/ownMove도3초 deadline으로 수정 후 **처음부터 전체 통합 재실행**: 62 회귀·전투160 backlog10회/missing token negative oracle·관련17·클라2, 총21 단계 exit0/final passed. 서버 공유 read/이동/각 worker 모드 회귀 포함, 제품/DB/패킷 변경 없음. 첫 단계128008ms는 성능 보증이 아니다.

AC-04: 실제 summary21개 검사·verification-pipeline-report.png 직접 열람(게임 캡처 아님). 구조14문서150링크/diffcheck 통과. 전체 새 실행은 workingDirectory 필드 추가 전 함수를 이미 로드한 상태였으며 해당 메타데이터 추가 후 별도 fixture 재실행. 실측도표 스크립트 첫 실행은 PowerShell 대소문자 무시로 typed Summary 변수와 객체 summary 충돌하여 실패, SummaryPath로 수정 후 재실행했다. 기존 경고/실DB·장기부하/최초 임시 wrapper 원인 확정은 미검증. main/정리 근거는 #79 최종 댓글.
