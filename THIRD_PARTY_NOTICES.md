# Third-Party Notices

이 문서는 프로젝트에 포함된 서드파티 에셋과 각 에셋의 라이선스를 정리한 목록입니다.
라이선스 전문은 `Content/Licenses/` 폴더에 보관하며, `Config/DefaultGame.ini`의
`DirectoriesToAlwaysStageAsNonUFS=(Path="Licenses")` 설정에 따라 패키지 빌드에도 텍스트 파일 형태로 함께 포함됩니다.

## 폰트

| 폰트 | 버전 | 저작권자 | 라이선스 | 공식 페이지 | 프로젝트 경로 | 라이선스 파일 |
|---|---|---|---|---|---|---|
| Pretendard | 1.3.9 | © 2021 Kil Hyung-jin | SIL OFL 1.1 | https://github.com/orioncactus/pretendard | `Content/ExternalAsset/Fonts/Pretendard` | `Content/Licenses/Fonts/Pretendard_OFL.txt` |
| D2Coding | 1.4.0 | © 2015 NAVER Corporation | SIL OFL 1.1 | https://github.com/naver/d2codingfont | `Content/ExternalAsset/Fonts/D2Coding` | `Content/Licenses/Fonts/D2Coding_OFL.txt` |

### 폰트 추가 및 수정 시 유의 사항

SIL OFL 1.1 폰트를 추가하거나 수정할 때는 다음 사항을 지켜야 합니다.

- 새 폰트를 추가할 때는 배포처에서 받은 라이선스 원문을 수정 없이 `Content/Licenses/Fonts/`에 복사하고, 위 표에 해당 폰트 정보를 추가합니다.
- 서브셋 생성, 고정폭 숫자 적용 등으로 폰트 파일을 수정한 경우 예약 폰트 이름(Reserved Font Name, 각 라이선스 파일 첫 줄에 적힌 이름)을 사용할 수 없으므로 다른 이름을 지정합니다. 이때 원본의 저작권 표시와 OFL 라이선스는 그대로 유지합니다.
- 폰트 파일만 단독으로 판매할 수 없습니다. 게임에 포함하여 배포하거나 판매하는 것은 허용됩니다.
