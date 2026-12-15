/**************************
 * @file        LogAnalyzer.inl
 * @date        2026-12-09
 * @author      msapi.info@mail.ru
 * @copyright   © 2021–2026 Maksim Andreevich Leonov
 *
 * This file is part of MSAPI.
 * License: see LICENSE.md
 * Contributor terms: see CONTRIBUTING.md
 *
 * This software is licensed under the Polyform Noncommercial License 1.0.0.
 * You may use, copy, modify, and distribute it for noncommercial purposes only.
 *
 * For commercial use, please contact: msapi.info@mail.ru
 *
 * Required Notice: MSAPI, copyright © 2021–2026 Maksim Andreevich Leonov, msapi.info@mail.ru
 */

#ifndef MSAPI_UNIT_TEST_LOG_ANALYZER_INL
#define MSAPI_UNIT_TEST_LOG_ANALYZER_INL

#include "../../../../library/source/help/logAnalyzer.inl"
#include "../../../../library/source/test/test.inl"
#include <sstream>

namespace MSAPI {

namespace Test {

namespace Unit {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Unit test for LogAnalyzer class.
 *
 * @return True if all tests passed and false if something went wrong.
 */
FORCE_INLINE [[nodiscard]] bool LogAnalyzer();

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] bool LogAnalyzer()
{
	LOG_INFO("MSAPI UNIT TEST Log Analyzer");

	// clang-format off
	constexpr std::string_view testLog{
		"# 2026-12-09 01:13:50.590672682 INFO     1061193 ObjectProtocol(52) MSAPI INTEGRATION TEST: Object protocol.\n"
		"# 2026-12-09 01:13:50.590799448 INFO     1061193 operator()(1111) Const parameter Name(2000001) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.590850746 INFO     1061193 operator()(1099) Const parameter Application state(2000002) is registered. Value: Paused.\n"
		"# 2026-12-09 01:13:50.590898435 INFO     1061193 operator()(60) Parameter Seconds between try to connect(1000001) is registered. Started value: 1, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.590918431 INFO     1061193 operator()(60) Parameter Limit of attempts to connection(1000002) is registered. Started value: 1000, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.590933795 INFO     1061193 operator()(60) Parameter Limit of connections from one IP(1000003) is registered. Started value: 5, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.590947836 INFO     1061193 operator()(60) Parameter Recv buffer size limit(1000004) is registered. Started value: 10485760, min: 1024, max: .\n"
		"# 2026-12-09 01:13:50.590973129 INFO     1061193 operator()(1099) Const parameter Server state(1000005) is registered. Value: Stopped.\n"
		"# 2026-12-09 01:13:50.590989710 INFO     1061193 operator()(1111) Const parameter Listen IP(1000006) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.591005759 INFO     1061193 operator()(1094) Const parameter Listen port(1000007) is registered. Value: 0.\n"
		"# 2026-12-09 01:13:50.591405470 INFO     1061194 Start(908) Starting server on 127.0.0.1:32191.\n"
		"# 2026-12-09 01:13:50.591549727 INFO     1061194 Start(942) Successfully server start.\n"
		"# 2026-12-09 01:13:50.591656962 INFO     1061193 operator()(1111) Const parameter Name(2000001) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.591704665 INFO     1061193 operator()(1099) Const parameter Application state(2000002) is registered. Value: Paused.\n"
		"# 2026-12-09 01:13:50.591727963 INFO     1061193 operator()(60) Parameter Seconds between try to connect(1000001) is registered. Started value: 1, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.591741755 INFO     1061193 operator()(60) Parameter Limit of attempts to connection(1000002) is registered. Started value: 1000, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.591753984 INFO     1061193 operator()(60) Parameter Limit of connections from one IP(1000003) is registered. Started value: 5, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.591769982 INFO     1061193 operator()(60) Parameter Recv buffer size limit(1000004) is registered. Started value: 10485760, min: 1024, max: .\n"
		"# 2026-12-09 01:13:50.591788483 INFO     1061193 operator()(1099) Const parameter Server state(1000005) is registered. Value: Stopped.\n"
		"# 2026-12-09 01:13:50.591801417 INFO     1061193 operator()(1111) Const parameter Listen IP(1000006) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.591815591 INFO     1061193 operator()(1094) Const parameter Listen port(1000007) is registered. Value: 0.\n"
		"# 2026-12-09 01:13:50.592031001 INFO     1061195 Start(908) Starting server on 127.0.0.1:61086.\n"
		"# 2026-12-09 01:13:50.592152637 INFO     1061195 Start(942) Successfully server start.\n"
		"# 2026-12-09 01:13:50.592405511 INFO     1061193 CreatePthread(1308) New Outcome connection id: 0.\n"
		"# 2026-12-09 01:13:50.592511294 INFO     1061194 RegisterConnectionFromIp(1491) Connection is allowed, ip: 127.0.0.1, connection id: 1. Connections per ip: 1.\n"
		"# 2026-12-09 01:13:50.592571029 INFO     1061194 CreatePthread(1308) New Income connection id: 1.\n"
		"# 2026-12-09 01:13:50.592624478 INFO     1061193 AssertImpl(406) PASSED: Instruments stream id is expected. 335 ns.\n"
		"# 2026-12-09 01:13:50.592659062 INFO     1061193 AssertImpl(406) PASSED: Order stream id is expected. 457 ns.\n"
		"# 2026-12-09 01:13:50.592678502 INFO     1061193 AssertImpl(406) PASSED: Instruments stream id is expected. 400 ns.\n"
		"# 2026-12-09 01:13:50.592694899 INFO     1061193 AssertImpl(406) PASSED: Order stream id is expected. 266 ns.\n"
		"# 2026-12-09 01:13:50.592746895 INFO     1061193 AssertImpl(406) PASSED: Cannot open stream without connection. 11808 ns.\n"
		"# 2026-12-09 01:13:50.592779429 INFO     1061193 AssertImpl(406) PASSED: Set connections to streams. 12092 ns.\n"
		"# 2026-12-09 01:13:50.592799340 INFO     1061193 AssertImpl(406) PASSED: Set connection id is expected. 692 ns.\n"
		"# 2026-12-09 01:13:50.592814987 INFO     1061193 AssertImpl(406) PASSED: Set connection id is expected. 762 ns.\n"
		"# 2026-12-09 01:13:50.592834796 INFO     1061193 AssertImpl(406) PASSED: Cannot open stream without filter. 3354 ns.\n"
		"# 2026-12-09 01:13:50.592875945 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 24392 ns.\n"
		"# 2026-12-09 01:13:50.592896814 INFO     1061193 AssertImpl(406) PASSED: Stream state is closed. 503 ns.\n"
		"# 2026-12-09 01:13:50.592911713 INFO     1061193 AssertImpl(406) PASSED: Snapshot is not done. 215 ns.\n"
		"# 2026-12-09 01:13:50.592940815 INFO     1061193 AssertImpl(406) PASSED: Cannot open stream with undefined type. 8558 ns.\n"
		"# 2026-12-09 01:13:50.592959014 INFO     1061193 AssertImpl(406) PASSED: Cannot open stream with max type. 2537 ns.\n"
		"# 2026-12-09 01:13:50.592974227 INFO     1061193 AssertImpl(406) PASSED: Invalid type keeps stream closed. 465 ns.\n"
		"# 2026-12-09 01:13:50.593049703 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 45381 ns.\n"
		"# 2026-12-09 01:13:50.593076611 INFO     1061193 AssertImpl(406) PASSED: Cannot open already opened stream. 3328 ns.\n"
		"# 2026-12-09 01:13:50.593423735 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + instrument + done. 328996 ns.\n"
		"# 2026-12-09 01:13:50.593456494 INFO     1061193 AssertImpl(406) PASSED: Client got one instrument. 479 ns.\n"
		"# 2026-12-09 01:13:50.593530661 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument. 59420 ns.\n"
		"# 2026-12-09 01:13:50.593549010 INFO     1061193 AssertImpl(406) PASSED: Stream snapshot is done. 527 ns.\n"
		"# 2026-12-09 01:13:50.593564758 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 682 ns.\n"
		"# 2026-12-09 01:13:50.593578968 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 3. 211 ns.\n"
		"# 2026-12-09 01:13:50.593640257 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 45314 ns.\n"
		"# 2026-12-09 01:13:50.593829836 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 2 instruments + done. 164521 ns.\n"
		"# 2026-12-09 01:13:50.593854308 INFO     1061193 AssertImpl(406) PASSED: Client got two instruments. 405 ns.\n"
		"# 2026-12-09 01:13:50.593880012 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №1. 12170 ns.\n"
		"# 2026-12-09 01:13:50.593908425 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №2. 14503 ns.\n"
		"# 2026-12-09 01:13:50.593924406 INFO     1061193 AssertImpl(406) PASSED: Stream snapshot is done. 571 ns.\n"
		"# 2026-12-09 01:13:50.593940051 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 652 ns.\n"
		"# 2026-12-09 01:13:50.593958164 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 4. 217 ns.\n"
		"# 2026-12-09 01:13:50.593975855 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 5430 ns.\n"
		"# 2026-12-09 01:13:50.594019972 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 28342 ns.\n"
		"# 2026-12-09 01:13:50.594213827 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 2 instruments + done. 162680 ns.\n"
		"# 2026-12-09 01:13:50.594234894 INFO     1061193 AssertImpl(406) PASSED: Client got two instruments. 426 ns.\n"
		"# 2026-12-09 01:13:50.594276835 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №1. 11424 ns.\n"
		"# 2026-12-09 01:13:50.594310573 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №2. 14137 ns.\n"
		"# 2026-12-09 01:13:50.594329250 INFO     1061193 AssertImpl(406) PASSED: Stream is snapshot done. 506 ns.\n"
		"# 2026-12-09 01:13:50.594344059 INFO     1061193 AssertImpl(406) PASSED: Stream state still is opened. 217 ns.\n"
		"# 2026-12-09 01:13:50.594553930 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 3 instruments + done. 192629 ns.\n"
		"# 2026-12-09 01:13:50.594578308 INFO     1061193 AssertImpl(406) PASSED: Client got three instruments. 241 ns.\n"
		"# 2026-12-09 01:13:50.594614436 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №3. 21268 ns.\n"
		"# 2026-12-09 01:13:50.594633562 INFO     1061193 AssertImpl(406) PASSED: Stream still is snapshot done. 591 ns.\n"
		"# 2026-12-09 01:13:50.594647973 INFO     1061193 AssertImpl(406) PASSED: Stream state still is opened. 249 ns.\n"
		"# 2026-12-09 01:13:50.594665072 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 5. 244 ns.\n"
		"# 2026-12-09 01:13:50.594705901 INFO     1061193 AssertImpl(406) PASSED: Instruments stream changed id on client close. 26006 ns.\n"
		"# 2026-12-09 01:13:50.594727162 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 527 ns.\n"
		"# 2026-12-09 01:13:50.594742802 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot flag is cleared. 230 ns.\n"
		"# 2026-12-09 01:13:50.594761316 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 5. 216 ns.\n"
		"# 2026-12-09 01:13:50.594776918 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 996 ns.\n"
		"# 2026-12-09 01:13:50.594797793 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 5341 ns.\n"
		"# 2026-12-09 01:13:50.594850739 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 34029 ns.\n"
		"# 2026-12-09 01:13:50.595044006 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + instrument + done. 163527 ns.\n"
		"# 2026-12-09 01:13:50.595066594 INFO     1061193 AssertImpl(406) PASSED: Client got one instrument. 481 ns.\n"
		"# 2026-12-09 01:13:50.595091970 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №3 from stream with filter. 10729 ns.\n"
		"# 2026-12-09 01:13:50.595111197 INFO     1061193 AssertImpl(406) PASSED: Stream is snapshot done. 704 ns.\n"
		"# 2026-12-09 01:13:50.595126100 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 690 ns.\n"
		"# 2026-12-09 01:13:50.595143885 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 3. 446 ns.\n"
		"# 2026-12-09 01:13:50.595158922 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 957 ns.\n"
		"# 2026-12-09 01:13:50.595177011 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 775 ns.\n"
		"# 2026-12-09 01:13:50.595195438 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 4715 ns.\n"
		"# 2026-12-09 01:13:50.595259721 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 45975 ns.\n"
		"# 2026-12-09 01:13:50.595444026 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 2 instruments + done. 162555 ns.\n"
		"# 2026-12-09 01:13:50.595464990 INFO     1061193 AssertImpl(406) PASSED: Client got two instruments. 429 ns.\n"
		"# 2026-12-09 01:13:50.595489388 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №2 from stream with filter. 10099 ns.\n"
		"# 2026-12-09 01:13:50.595533472 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №3 from stream with filter. 14225 ns.\n"
		"# 2026-12-09 01:13:50.595553169 INFO     1061193 AssertImpl(406) PASSED: Stream is snapshot done. 578 ns.\n"
		"# 2026-12-09 01:13:50.595568463 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 660 ns.\n"
		"# 2026-12-09 01:13:50.595585948 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 4. 451 ns.\n"
		"# 2026-12-09 01:13:50.595601199 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 871 ns.\n"
		"# 2026-12-09 01:13:50.595620590 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 523 ns.\n"
		"# 2026-12-09 01:13:50.595634348 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 483 ns.\n"
		"# 2026-12-09 01:13:50.595650320 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 286 ns.\n"
		"# 2026-12-09 01:13:50.595667048 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 4531 ns.\n"
		"# 2026-12-09 01:13:50.595744567 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 61161 ns.\n"
		"# 2026-12-09 01:13:50.595927328 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 2 instruments + done. 162172 ns.\n"
		"# 2026-12-09 01:13:50.595948097 INFO     1061193 AssertImpl(406) PASSED: Client got two instruments. 434 ns.\n"
		"# 2026-12-09 01:13:50.595970885 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №2. 9666 ns.\n"
		"# 2026-12-09 01:13:50.596000351 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №3. 12917 ns.\n"
		"# 2026-12-09 01:13:50.596017557 INFO     1061193 AssertImpl(406) PASSED: Stream is snapshot done. 478 ns.\n"
		"# 2026-12-09 01:13:50.596031062 INFO     1061193 AssertImpl(406) PASSED: Stream state still is opened. 220 ns.\n"
		"# 2026-12-09 01:13:50.596244362 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 3 instruments + done. 187220 ns.\n"
		"# 2026-12-09 01:13:50.596267189 INFO     1061193 AssertImpl(406) PASSED: Client got three instruments. 385 ns.\n"
		"# 2026-12-09 01:13:50.596299949 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №4. 19691 ns.\n"
		"# 2026-12-09 01:13:50.596317580 INFO     1061193 AssertImpl(406) PASSED: Stream still is snapshot done. 542 ns.\n"
		"# 2026-12-09 01:13:50.596330911 INFO     1061193 AssertImpl(406) PASSED: Stream state still is opened. 217 ns.\n"
		"# 2026-12-09 01:13:50.596346776 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 5. 240 ns.\n"
		"# 2026-12-09 01:13:50.596542338 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 4 instruments + done. 181554 ns.\n"
		"# 2026-12-09 01:13:50.596565351 INFO     1061193 AssertImpl(406) PASSED: Client got four instruments. 394 ns.\n"
		"# 2026-12-09 01:13:50.596601332 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №5. 23473 ns.\n"
		"# 2026-12-09 01:13:50.596616553 INFO     1061193 AssertImpl(406) PASSED: Stream still is snapshot done. 512 ns.\n"
		"# 2026-12-09 01:13:50.596628637 INFO     1061193 AssertImpl(406) PASSED: Stream state still is opened. 206 ns.\n"
		"# 2026-12-09 01:13:50.596643313 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 6. 184 ns.\n"
		"# 2026-12-09 01:13:50.596672289 INFO     1061193 AssertImpl(406) PASSED: Instruments stream changed id on client close. 17390 ns.\n"
		"# 2026-12-09 01:13:50.596689521 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 433 ns.\n"
		"# 2026-12-09 01:13:50.596711380 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot flag is cleared. 177 ns.\n"
		"# 2026-12-09 01:13:50.596725004 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 6. 218 ns.\n"
		"# 2026-12-09 01:13:50.600180063 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 1687 ns.\n"
		"# 2026-12-09 01:13:50.600203677 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 231 ns.\n"
		"# 2026-12-09 01:13:50.600211389 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 205 ns.\n"
		"# 2026-12-09 01:13:50.600220307 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 2838 ns.\n"
		"# 2026-12-09 01:13:50.600227345 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 224 ns.\n"
		"# 2026-12-09 01:13:50.600233094 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot flag is cleared. 90 ns.\n"
		"# 2026-12-09 01:13:50.600238956 INFO     1061193 AssertImpl(406) PASSED: Order stream state is closed. 207 ns.\n"
		"# 2026-12-09 01:13:50.600244698 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot flag is cleared. 88 ns.\n"
		"# 2026-12-09 01:13:50.600280467 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 28878 ns.\n"
		"# 2026-12-09 01:13:50.600290759 INFO     1061193 AssertImpl(406) PASSED: Try open stream without filter. 1643 ns.\n"
		"# 2026-12-09 01:13:50.600298277 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 216 ns.\n"
		"# 2026-12-09 01:13:50.600304452 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 232 ns.\n"
		"# 2026-12-09 01:13:50.600312717 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 203 ns.\n"
		"# 2026-12-09 01:13:50.600320800 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 2371 ns.\n"
		"# 2026-12-09 01:13:50.600357335 INFO     1061193 AssertImpl(406) PASSED: Order stream is opened. 29070 ns.\n"
		"# 2026-12-09 01:13:50.600526656 INFO     1061193 AssertImpl(406) PASSED: Client's actions: 2 opened + 1 instrument + 1 order + 2 done. 156477 ns.\n"
		"# 2026-12-09 01:13:50.600540335 INFO     1061193 AssertImpl(406) PASSED: Client got one instrument. 256 ns.\n"
		"# 2026-12-09 01:13:50.600552296 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №2. 6166 ns.\n"
		"# 2026-12-09 01:13:50.600560154 INFO     1061193 AssertImpl(406) PASSED: Client got one order. 98 ns.\n"
		"# 2026-12-09 01:13:50.600597253 INFO     1061193 AssertImpl(406) PASSED: Client got equal order №2. 31204 ns.\n"
		"# 2026-12-09 01:13:50.600606320 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state still is opened. 244 ns.\n"
		"# 2026-12-09 01:13:50.600612431 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 100 ns.\n"
		"# 2026-12-09 01:13:50.600619883 INFO     1061193 AssertImpl(406) PASSED: Order stream state still is opened. 336 ns.\n"
		"# 2026-12-09 01:13:50.600627419 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 100 ns.\n"
		"# 2026-12-09 01:13:50.600633542 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 6. 102 ns.\n"
		"# 2026-12-09 01:13:50.600824009 INFO     1061193 AssertImpl(406) PASSED: Client's actions: 2 opened + 2 instrument + 2 order + 2 done. 181934 ns.\n"
		"# 2026-12-09 01:13:50.600837062 INFO     1061193 AssertImpl(406) PASSED: Client got two instruments. 252 ns.\n"
		"# 2026-12-09 01:13:50.600850408 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №3. 7273 ns.\n"
		"# 2026-12-09 01:13:50.600858454 INFO     1061193 AssertImpl(406) PASSED: Client got two orders. 100 ns.\n"
		"# 2026-12-09 01:13:50.600879094 INFO     1061193 AssertImpl(406) PASSED: Client got equal order №3. 5491 ns.\n"
		"# 2026-12-09 01:13:50.600899044 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state still is opened. 232 ns.\n"
		"# 2026-12-09 01:13:50.600905008 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 115 ns.\n"
		"# 2026-12-09 01:13:50.600911672 INFO     1061193 AssertImpl(406) PASSED: Order stream state still is opened. 196 ns.\n"
		"# 2026-12-09 01:13:50.600918154 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 87 ns.\n"
		"# 2026-12-09 01:13:50.600924824 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 8. 96 ns.\n"
		"# 2026-12-09 01:13:50.601104563 INFO     1061193 AssertImpl(406) PASSED: Client's actions: 2 opened + 3 instrument + 3 order + 2 done. 172557 ns.\n"
		"# 2026-12-09 01:13:50.601117835 INFO     1061193 AssertImpl(406) PASSED: Client got three instruments. 274 ns.\n"
		"# 2026-12-09 01:13:50.601133028 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №4. 9165 ns.\n"
		"# 2026-12-09 01:13:50.601140852 INFO     1061193 AssertImpl(406) PASSED: Client got three orders. 235 ns.\n"
		"# 2026-12-09 01:13:50.601152709 INFO     1061193 AssertImpl(406) PASSED: Client got equal order №4. 5991 ns.\n"
		"# 2026-12-09 01:13:50.601160979 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state still is opened. 196 ns.\n"
		"# 2026-12-09 01:13:50.601167040 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 96 ns.\n"
		"# 2026-12-09 01:13:50.601173623 INFO     1061193 AssertImpl(406) PASSED: Order stream state still is opened. 186 ns.\n"
		"# 2026-12-09 01:13:50.601180125 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 101 ns.\n"
		"# 2026-12-09 01:13:50.601187352 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is 10. 98 ns.\n"
		"# 2026-12-09 01:13:50.601195987 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state still is opened. 3132 ns.\n"
		"# 2026-12-09 01:13:50.601203537 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 96 ns.\n"
		"# 2026-12-09 01:13:50.601209470 INFO     1061193 AssertImpl(406) PASSED: Order stream state still is opened. 205 ns.\n"
		"# 2026-12-09 01:13:50.601216443 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 94 ns.\n"
		"# 2026-12-09 01:13:50.601222603 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 10. 96 ns.\n"
		"# 2026-12-09 01:13:50.601241306 INFO     1061193 AssertImpl(406) PASSED: Instruments stream changed id on client close. 11690 ns.\n"
		"# 2026-12-09 01:13:50.601250454 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 208 ns.\n"
		"# 2026-12-09 01:13:50.601257636 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot flag is cleared. 91 ns.\n"
		"# 2026-12-09 01:13:50.601270542 INFO     1061193 AssertImpl(406) PASSED: Order stream changed id on client close. 7124 ns.\n"
		"# 2026-12-09 01:13:50.601278485 INFO     1061193 AssertImpl(406) PASSED: Order stream state is closed. 211 ns.\n"
		"# 2026-12-09 01:13:50.601284792 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot flag is cleared. 89 ns.\n"
		"# 2026-12-09 01:13:50.601291771 INFO     1061193 AssertImpl(406) PASSED: Client's actions number is still 10. 91 ns.\n"
		"# 2026-12-09 01:13:50.601297937 INFO     1061193 AssertImpl(406) PASSED: Instruments stream id is expected. 137 ns.\n"
		"# 2026-12-09 01:13:50.601305283 INFO     1061193 AssertImpl(406) PASSED: Order stream id is expected. 92 ns.\n"
		"# 2026-12-09 01:13:50.601317336 INFO     1061193 AssertImpl(406) PASSED: Client still got three instruments. 102 ns.\n"
		"# 2026-12-09 01:13:50.601324290 INFO     1061193 AssertImpl(406) PASSED: Client still got three orders. 92 ns.\n"
		"# 2026-12-09 01:13:50.601353501 INFO     1061193 AssertImpl(406) PASSED: Order stream is opened. 21760 ns.\n"
		"# 2026-12-09 01:13:50.601518650 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + 3 orders + done. 156142 ns.\n"
		"# 2026-12-09 01:13:50.601528246 INFO     1061193 AssertImpl(406) PASSED: Client still got three orders. 206 ns.\n"
		"# 2026-12-09 01:13:50.601534202 INFO     1061193 AssertImpl(406) PASSED: Order stream state is opened. 266 ns.\n"
		"# 2026-12-09 01:13:50.601541138 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 108 ns.\n"
		"# 2026-12-09 01:13:50.601551184 INFO     1061193 operator()(1111) Const parameter Name(2000001) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.601563988 INFO     1061193 operator()(1099) Const parameter Application state(2000002) is registered. Value: Paused.\n"
		"# 2026-12-09 01:13:50.601575159 INFO     1061193 operator()(60) Parameter Seconds between try to connect(1000001) is registered. Started value: 1, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.601584046 INFO     1061193 operator()(60) Parameter Limit of attempts to connection(1000002) is registered. Started value: 1000, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.601591492 INFO     1061193 operator()(60) Parameter Limit of connections from one IP(1000003) is registered. Started value: 5, min: 1, max: .\n"
		"# 2026-12-09 01:13:50.601598736 INFO     1061193 operator()(60) Parameter Recv buffer size limit(1000004) is registered. Started value: 10485760, min: 1024, max: .\n"
		"# 2026-12-09 01:13:50.601608086 INFO     1061193 operator()(1099) Const parameter Server state(1000005) is registered. Value: Stopped.\n"
		"# 2026-12-09 01:13:50.601621224 INFO     1061193 operator()(1111) Const parameter Listen IP(1000006) is registered. Value: .\n"
		"# 2026-12-09 01:13:50.601629915 INFO     1061193 operator()(1094) Const parameter Listen port(1000007) is registered. Value: 0.\n"
		"# 2026-12-09 01:13:50.601779212 INFO     1061198 Start(908) Starting server on 127.0.0.1:8713.\n"
		"# 2026-12-09 01:13:50.601848120 INFO     1061198 Start(942) Successfully server start.\n"
		"# 2026-12-09 01:13:50.602004802 INFO     1061193 CreatePthread(1308) New Outcome connection id: 2.\n"
		"# 2026-12-09 01:13:50.602062306 INFO     1061198 RegisterConnectionFromIp(1491) Connection is allowed, ip: 127.0.0.1, connection id: 3. Connections per ip: 1.\n"
		"# 2026-12-09 01:13:50.602097639 INFO     1061198 CreatePthread(1308) New Income connection id: 3.\n"
		"# 2026-12-09 01:13:50.602135008 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is reassigned to second distributor. 587949 ns.\n"
		"# 2026-12-09 01:13:50.602148566 INFO     1061193 AssertImpl(406) PASSED: Set connection id is expected. 347 ns.\n"
		"# 2026-12-09 01:13:50.602157077 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 427 ns.\n"
		"# 2026-12-09 01:13:50.602166233 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 3029 ns.\n"
		"# 2026-12-09 01:13:50.602193252 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 19198 ns.\n"
		"# 2026-12-09 01:13:50.602360634 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + instrument + done. 157240 ns.\n"
		"# 2026-12-09 01:13:50.602370899 INFO     1061193 AssertImpl(406) PASSED: Client got four instruments. 238 ns.\n"
		"# 2026-12-09 01:13:50.602392899 INFO     1061193 AssertImpl(406) PASSED: Client got equal instrument №6 from second distributor. 15906 ns.\n"
		"# 2026-12-09 01:13:50.602401541 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is closed. 623 ns.\n"
		"# 2026-12-09 01:13:50.602415591 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 328 ns.\n"
		"# 2026-12-09 01:13:50.602424124 WARNING  1061193 SetStream(1845) Stream id: 5 cannot be re assigned to new connection during its current state.\n"
		"# 2026-12-09 01:13:50.602430566 INFO     1061193 AssertImpl(406) PASSED: Order stream reassign fails while stream is opened. 6872 ns.\n"
		"# 2026-12-09 01:13:50.602438690 INFO     1061193 AssertImpl(406) PASSED: Associated connection id is not changed. 392 ns.\n"
		"# 2026-12-09 01:13:50.602465808 INFO     1061193 AssertImpl(406) PASSED: Order stream changed id on client close. 19006 ns.\n"
		"# 2026-12-09 01:13:50.602474890 INFO     1061193 AssertImpl(406) PASSED: Order stream state is closed. 240 ns.\n"
		"# 2026-12-09 01:13:50.602481817 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot flag is cleared. 122 ns.\n"
		"# 2026-12-09 01:13:50.602492009 INFO     1061193 AssertImpl(406) PASSED: Order stream is reassigned to second distributor after close. 3025 ns.\n"
		"# 2026-12-09 01:13:50.602500132 INFO     1061193 AssertImpl(406) PASSED: Set connection id is expected. 351 ns.\n"
		"# 2026-12-09 01:13:50.602509027 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 2554 ns.\n"
		"# 2026-12-09 01:13:50.602519031 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 2549 ns.\n"
		"# 2026-12-09 01:13:50.602543964 INFO     1061193 AssertImpl(406) PASSED: Order stream is opened. 16991 ns.\n"
		"# 2026-12-09 01:13:50.602712193 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + order + done. 157547 ns.\n"
		"# 2026-12-09 01:13:50.602725207 INFO     1061193 AssertImpl(406) PASSED: Client got four orders. 329 ns.\n"
		"# 2026-12-09 01:13:50.602745271 INFO     1061193 AssertImpl(406) PASSED: Client got equal order №6 from second distributor. 11703 ns.\n"
		"# 2026-12-09 01:13:50.602754506 INFO     1061193 AssertImpl(406) PASSED: Order stream state is closed. 821 ns.\n"
		"# 2026-12-09 01:13:50.602762820 INFO     1061193 AssertImpl(406) PASSED: Order stream snapshot is done. 521 ns.\n"
		"# 2026-12-09 01:13:50.602776168 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is reassigned back to first distributor. 3315 ns.\n"
		"# 2026-12-09 01:13:50.602784830 INFO     1061193 AssertImpl(406) PASSED: Set connection id is expected. 381 ns.\n"
		"# 2026-12-09 01:13:50.602791817 INFO     1061193 AssertImpl(406) PASSED: Filters count after setting. 387 ns.\n"
		"# 2026-12-09 01:13:50.602802393 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 3062 ns.\n"
		"# 2026-12-09 01:13:50.602828390 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 17944 ns.\n"
		"# 2026-12-09 01:13:50.602994374 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + instrument + done. 156373 ns.\n"
		"# 2026-12-09 01:13:50.603004446 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is opened. 581 ns.\n"
		"# 2026-12-09 01:13:50.603012829 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 241 ns.\n"
		"# 2026-12-09 01:13:50.603043081 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is failed after distributor stop. 23117 ns.\n"
		"# 2026-12-09 01:13:50.603187933 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is remained. 326 ns.\n"
		"# 2026-12-09 01:13:50.603204598 INFO     1061193 AssertImpl(406) PASSED: Failed issue is expected. 183 ns.\n"
		"# 2026-12-09 01:13:50.603212048 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 3413 ns.\n"
		"# 2026-12-09 01:13:50.603254236 INFO     1061196 Recv(719) Socket is closed by other side, connection id: 0.\n"
		"# 2026-12-09 01:13:50.603285621 INFO     1061197 Close(1441) Income connection is closed, id: 1, 127.0.0.1:32191. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.603311268 INFO     1061196 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.603362037 INFO     1061196 Close(1401) Outcome connection is closed, id: 0, 127.0.0.1:32191, do reconnection: false. Active connections counter: 1.\n"
		"# 2026-12-09 01:13:50.614880795 INFO     1061193 AssertImpl(406) PASSED: Client application state is paused. 171201 ns.\n"
		"# 2026-12-09 01:13:50.614933890 INFO     1061193 AssertImpl(406) PASSED: Instrument stream open fails over dead connection. 13544 ns.\n"
		"# 2026-12-09 01:13:50.614952206 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is remained. 13801 ns.\n"
		"# 2026-12-09 01:13:50.614956990 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is remained. 165 ns.\n"
		"# 2026-12-09 01:13:50.614960384 INFO     1061193 AssertImpl(406) PASSED: Client's actions: stream failed. 121 ns.\n"
		"# 2026-12-09 01:13:50.615057917 INFO     1061193 CreatePthread(1308) New Outcome connection id: 4.\n"
		"# 2026-12-09 01:13:50.615074133 INFO     1061194 RegisterConnectionFromIp(1491) Connection is allowed, ip: 127.0.0.1, connection id: 5. Connections per ip: 1.\n"
		"# 2026-12-09 01:13:50.615093272 INFO     1061194 CreatePthread(1308) New Income connection id: 5.\n"
		"# 2026-12-09 01:13:50.615156543 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is reassigned to distributor again. 192492 ns.\n"
		"# 2026-12-09 01:13:50.615174069 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 12932 ns.\n"
		"# 2026-12-09 01:13:50.615335517 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is opened. 156785 ns.\n"
		"# 2026-12-09 01:13:50.615340159 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is cleared. 566 ns.\n"
		"# 2026-12-09 01:13:50.615497282 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + done and instrument is dropped as client is paused. 153605 ns.\n"
		"# 2026-12-09 01:13:50.615501549 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is opened. 229 ns.\n"
		"# 2026-12-09 01:13:50.615505089 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 68 ns.\n"
		"# 2026-12-09 01:13:50.615518335 INFO     1061201 Recv(719) Socket is closed by other side, connection id: 4.\n"
		"# 2026-12-09 01:13:50.615589579 INFO     1061201 Close(1401) Outcome connection is closed, id: 4, 127.0.0.1:32191, do reconnection: false. Active connections counter: 1.\n"
		"# 2026-12-09 01:13:50.615611382 INFO     1061202 Close(1441) Income connection is closed, id: 5, 127.0.0.1:32191. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.615704215 INFO     1061193 AssertImpl(406) PASSED: Client's actions: stream failed. 195832 ns.\n"
		"# 2026-12-09 01:13:50.615709471 INFO     1061193 AssertImpl(406) PASSED: Instrument stream state is failed after distributor closes connection. 320 ns.\n"
		"# 2026-12-09 01:13:50.615713597 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is remained. 187 ns.\n"
		"# 2026-12-09 01:13:50.615717245 INFO     1061193 AssertImpl(406) PASSED: Failed issue is expected. 111 ns.\n"
		"# 2026-12-09 01:13:50.615722139 INFO     1061193 AssertImpl(406) PASSED: Failed instruments stream does not change id on close. 1348 ns.\n"
		"# 2026-12-09 01:13:50.615725776 INFO     1061193 AssertImpl(406) PASSED: Failed instruments stream state does not change state on close. 515 ns.\n"
		"# 2026-12-09 01:13:50.615729300 INFO     1061193 AssertImpl(406) PASSED: Failed instruments stream snapshot flag is remained on close. 141 ns.\n"
		"# 2026-12-09 01:13:50.615744154 INFO     1061193 HandleRunRequest(867) Parameters are valid, set state to Running.\n"
		"# 2026-12-09 01:13:50.615776262 INFO     1061193 CreatePthread(1308) New Outcome connection id: 6.\n"
		"# 2026-12-09 01:13:50.615808323 INFO     1061194 RegisterConnectionFromIp(1491) Connection is allowed, ip: 127.0.0.1, connection id: 7. Connections per ip: 1.\n"
		"# 2026-12-09 01:13:50.615844070 INFO     1061194 CreatePthread(1308) New Income connection id: 7.\n"
		"# 2026-12-09 01:13:50.615849672 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is assigned after client reconnect. 105070 ns.\n"
		"# 2026-12-09 01:13:50.615858808 INFO     1061193 AssertImpl(406) PASSED: Filter is set. 3103 ns.\n"
		"# 2026-12-09 01:13:50.615873713 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 10678 ns.\n"
		"# 2026-12-09 01:13:50.616032445 INFO     1061193 AssertImpl(406) PASSED: Client's actions: opened + instrument + done before client close. 153878 ns.\n"
		"# 2026-12-09 01:13:50.616042229 INFO     1061193 AssertImpl(406) PASSED: Client got one instrument before client close. 191 ns.\n"
		"# 2026-12-09 01:13:50.616045728 INFO     1061193 AssertImpl(406) PASSED: Client got instrument before client close. 223 ns.\n"
		"# 2026-12-09 01:13:50.616049259 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is opened. 256 ns.\n"
		"# 2026-12-09 01:13:50.616052554 INFO     1061193 AssertImpl(406) PASSED: Instrument stream snapshot is done. 169 ns.\n"
		"# 2026-12-09 01:13:50.616065266 INFO     1061204 Recv(719) Socket is closed by other side, connection id: 7.\n"
		"# 2026-12-09 01:13:50.616126649 INFO     1061204 Close(1441) Income connection is closed, id: 7, 127.0.0.1:32191. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.616140978 INFO     1061203 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616155653 INFO     1061203 Close(1401) Outcome connection is closed, id: 6, 127.0.0.1:32191, do reconnection: false. Active connections counter: 1.\n"
		"# 2026-12-09 01:13:50.616200479 INFO     1061193 AssertImpl(406) PASSED: Client application is paused after client connection close. 143397 ns.\n"
		"# 2026-12-09 01:13:50.616217301 INFO     1061193 AssertImpl(406) PASSED: Client's actions: stream failed after client close. 157 ns.\n"
		"# 2026-12-09 01:13:50.616221695 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is failed. 163 ns.\n"
		"# 2026-12-09 01:13:50.616225480 INFO     1061193 AssertImpl(406) PASSED: Failed issue is expected. 114 ns.\n"
		"# 2026-12-09 01:13:50.616229616 INFO     1061193 HandleRunRequest(867) Parameters are valid, set state to Running.\n"
		"# 2026-12-09 01:13:50.616265486 INFO     1061193 CreatePthread(1308) New Outcome connection id: 8.\n"
		"# 2026-12-09 01:13:50.616272605 INFO     1061194 RegisterConnectionFromIp(1491) Connection is allowed, ip: 127.0.0.1, connection id: 9. Connections per ip: 1.\n"
		"# 2026-12-09 01:13:50.616277018 INFO     1061194 CreatePthread(1308) New Income connection id: 9.\n"
		"# 2026-12-09 01:13:50.616306848 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is reassigned after client connection cleanup. 77253 ns.\n"
		"# 2026-12-09 01:13:50.616315224 INFO     1061193 AssertImpl(406) PASSED: Filter is set again. 3260 ns.\n"
		"# 2026-12-09 01:13:50.616331662 INFO     1061193 AssertImpl(406) PASSED: Instrument stream is reopened. 12220 ns.\n"
		"# 2026-12-09 01:13:50.616491743 INFO     1061193 AssertImpl(406) PASSED: Client's actions: reopened + instrument + done after client cleanup. 155529 ns.\n"
		"# 2026-12-09 01:13:50.616496890 INFO     1061193 AssertImpl(406) PASSED: Client got one instrument after client cleanup. 285 ns.\n"
		"# 2026-12-09 01:13:50.616500548 INFO     1061193 AssertImpl(406) PASSED: Client got instrument after client cleanup. 127 ns.\n"
		"# 2026-12-09 01:13:50.616508640 INFO     1061193 AssertImpl(406) PASSED: Reopened instrument stream is opened. 218 ns.\n"
		"# 2026-12-09 01:13:50.616512729 INFO     1061193 AssertImpl(406) PASSED: Reopened instrument stream snapshot is done. 71 ns.\n"
		"# 2026-12-09 01:13:50.616516350 WARNING  1061193 SetConnectionData(2139) Reject attempt to set connection data as nullptr to stream id: .\n"
		"# 2026-12-09 01:13:50.616520200 INFO     1061193 AssertImpl(406) PASSED: Failed to set nullptr as connection. 4055 ns.\n"
		"# 2026-12-09 01:13:50.616524043 INFO     1061193 AssertImpl(406) PASSED: Associated connection id is not changed. 309 ns.\n"
		"# 2026-12-09 01:13:50.616528337 INFO     1061193 AssertImpl(406) PASSED: Client does not have unhandled actions. 236 ns.\n"
		"# 2026-12-09 01:13:50.616532326 INFO     1061193 AssertImpl(406) PASSED: Distributor does not have unhandled actions. 172 ns.\n"
		"# 2026-12-09 01:13:50.616536192 INFO     1061193 AssertImpl(406) PASSED: Distributor2 does not have unhandled actions. 182 ns.\n"
		"# 2026-12-09 01:13:50.616539527 INFO     1061193 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616543122 INFO     1061193 Stop(1004) Server is stopping.\n"
		"# 2026-12-09 01:13:50.616573645 INFO     1061193 Close(1441) Income connection is closed, id: 3, 127.0.0.1:8713. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.616579275 INFO     1061193 Stop(1036) Connections are closed.\n"
		"# 2026-12-09 01:13:50.616600860 INFO     1061193 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616605327 INFO     1061193 Stop(1004) Server is stopping.\n"
		"# 2026-12-09 01:13:50.616611681 INFO     1061199 Recv(719) Socket is closed by other side, connection id: 2.\n"
		"# 2026-12-09 01:13:50.616630609 INFO     1061205 Recv(719) Socket is closed by other side, connection id: 8.\n"
		"# 2026-12-09 01:13:50.616661663 INFO     1061193 Close(1441) Income connection is closed, id: 9, 127.0.0.1:32191. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.616666650 INFO     1061193 Stop(1036) Connections are closed.\n"
		"# 2026-12-09 01:13:50.616670874 INFO     1061199 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616713972 INFO     1061199 Close(1401) Outcome connection is closed, id: 2, 127.0.0.1:8713, do reconnection: false. Active connections counter: 1.\n"
		"# 2026-12-09 01:13:50.616745738 INFO     1061205 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616765417 INFO     1061193 HandlePauseRequest(869) Set state to Paused.\n"
		"# 2026-12-09 01:13:50.616769460 INFO     1061193 Stop(1004) Server is stopping.\n"
		"# 2026-12-09 01:13:50.616796571 INFO     1061205 Close(1401) Outcome connection is closed, id: 8, 127.0.0.1:32191, do reconnection: false. Active connections counter: 0.\n"
		"# 2026-12-09 01:13:50.616811492 INFO     1061193 Stop(1036) Connections are closed.\n"
		"# 2026-12-09 01:13:50.616832954 INFO     1061193 ~Test(210) All assertions counter: 244, passed: 244. Passed, elapsed wall time: 24217739 ns.\n"
	};
	// clang-format on

	std::string path;
	path.resize(512);
	Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		LOG_ERROR("Cannot get executable path");
		return false;
	}

	path += "testData/";

	struct Cleaner {
		const std::string_view path;

		FORCE_INLINE Cleaner(const std::string_view path) noexcept
			: path{ path }
		{
		}

		FORCE_INLINE ~Cleaner() noexcept
		{
			if (!path.empty() && IO::HasPath(path)) {
				if (!IO::Remove</*Buffer=*/512>(path)) {
					LOG_ERROR_NEW("Cannot remove test dir: {}, clean it before next test execution", path);
				}
			}
		}
	} cleaner{ path };

	RETURN_IF_FALSE((IO::CreateDir</*Mode=*/0755, /*Buffer=*/512>(std::string_view{ path })));

	const std::string testLogPath{ path + "somename.log" };

	IO::FileGuard file{ std::string_view{ testLogPath }, O_CREAT | O_RDWR, 0600 };
	if (file.value == -1) [[unlikely]] {
		LOG_ERROR_NEW("Cannot open test log file: {}", testLogPath);
		return false;
	}

	if (write(file.value, testLog.data(), testLog.size()) == -1) [[unlikely]] {
		const auto error{ errno };
		LOG_ERROR_NEW("Cannot write to test log. Error №{}: {}", error, std::strerror(error));
		return false;
	}

	struct EntityTestData {
		const Timer timestamp;
		const Timer::Duration duration;
		const std::string_view functionAndLine;
		const std::string_view text;
	};

	struct BranchTestData {
		const uint64_t pthreadId;
		std::vector<EntityTestData> entities;
		const Timer minTimestamp;
		const Timer maxTimestamp;
	};

	MSAPI::Test::Test t;
	MSAPI::LogAnalyzer logAnalyzer;
	SString<512> ssTestLogPath;

	// 1. Construct log analyzer from the given log file.
	RETURN_IF_FALSE(t.Assert(ssTestLogPath.Copy(testLogPath), true, "Copy test log path"));
	RETURN_IF_FALSE(
		t.Assert(logAnalyzer.Construct</*BufferSize=*/1024>(ssTestLogPath), true, "Construct log analyzer"));
	RETURN_IF_FALSE(t.Assert(logAnalyzer.IsConstructed(), true, "Log analyzer is constructed"));
	const auto& views{ logAnalyzer.GetTrees() };
	RETURN_IF_FALSE(t.Assert(views.size(), 1, "Log analyzer contains one tree"));
	const auto& branchViews{ views.begin()->GetBranchViews() };
	RETURN_IF_FALSE(t.Assert(branchViews.size(), 12, "Tree contains 12 branch views"));

	// Every fixture timestamp falls within 2026-12-09 01:13:50 UTC.
	constexpr int64_t timestampSeconds{ 1796778830 };

	// clang-format off
	const std::array<BranchTestData, 12> branchTestData{{
		{ 1061193, {
			{ { timestampSeconds, 590672682 }, Timer::Duration{ 0 }, "ObjectProtocol(52)", "MSAPI INTEGRATION TEST: Object protocol" },
			{ { timestampSeconds, 590799448 }, Timer::Duration{ 126766 }, "operator()(1111)", "Const parameter" },
			{ { timestampSeconds, 590850746 }, Timer::Duration{ 51298 }, "operator()(1099)", "Const parameter" },
			{ { timestampSeconds, 590898435 }, Timer::Duration{ 47689 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 590918431 }, Timer::Duration{ 19996 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 590933795 }, Timer::Duration{ 15364 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 590947836 }, Timer::Duration{ 14041 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 590973129 }, Timer::Duration{ 25293 }, "operator()(1099)", "Const parameter" },
			{ { timestampSeconds, 590989710 }, Timer::Duration{ 16581 }, "operator()(1111)", "Const parameter" },
			{ { timestampSeconds, 591005759 }, Timer::Duration{ 16049 }, "operator()(1094)", "Const parameter Listen port(1000007) is registered. Value: 0" },
			{ { timestampSeconds, 591656962 }, Timer::Duration{ 651203 }, "operator()(1111)", "Const parameter" },
			{ { timestampSeconds, 591704665 }, Timer::Duration{ 47703 }, "operator()(1099)", "Const parameter" },
			{ { timestampSeconds, 591727963 }, Timer::Duration{ 23298 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 591741755 }, Timer::Duration{ 13792 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 591753984 }, Timer::Duration{ 12229 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 591769982 }, Timer::Duration{ 15998 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 591788483 }, Timer::Duration{ 18501 }, "operator()(1099)", "Const parameter" },
			{ { timestampSeconds, 591801417 }, Timer::Duration{ 12934 }, "operator()(1111)", "Const parameter" },
			{ { timestampSeconds, 591815591 }, Timer::Duration{ 14174 }, "operator()(1094)", "Const parameter Listen port(1000007) is registered. Value: 0" },
			{ { timestampSeconds, 592405511 }, Timer::Duration{ 589920 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 592624478 }, Timer::Duration{ 218967 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592659062 }, Timer::Duration{ 34584 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592678502 }, Timer::Duration{ 19440 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592694899 }, Timer::Duration{ 16397 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592746895 }, Timer::Duration{ 51996 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592779429 }, Timer::Duration{ 32534 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592799340 }, Timer::Duration{ 19911 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592814987 }, Timer::Duration{ 15647 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592834796 }, Timer::Duration{ 19809 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592875945 }, Timer::Duration{ 41149 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592896814 }, Timer::Duration{ 20869 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592911713 }, Timer::Duration{ 14899 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592940815 }, Timer::Duration{ 29102 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592959014 }, Timer::Duration{ 18199 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 592974227 }, Timer::Duration{ 15213 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593049703 }, Timer::Duration{ 75476 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593076611 }, Timer::Duration{ 26908 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593423735 }, Timer::Duration{ 347124 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593456494 }, Timer::Duration{ 32759 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593530661 }, Timer::Duration{ 74167 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593549010 }, Timer::Duration{ 18349 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593564758 }, Timer::Duration{ 15748 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593578968 }, Timer::Duration{ 14210 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593640257 }, Timer::Duration{ 61289 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593829836 }, Timer::Duration{ 189579 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593854308 }, Timer::Duration{ 24472 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593880012 }, Timer::Duration{ 25704 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593908425 }, Timer::Duration{ 28413 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593924406 }, Timer::Duration{ 15981 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593940051 }, Timer::Duration{ 15645 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593958164 }, Timer::Duration{ 18113 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 593975855 }, Timer::Duration{ 17691 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594019972 }, Timer::Duration{ 44117 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594213827 }, Timer::Duration{ 193855 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594234894 }, Timer::Duration{ 21067 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594276835 }, Timer::Duration{ 41941 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594310573 }, Timer::Duration{ 33738 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594329250 }, Timer::Duration{ 18677 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594344059 }, Timer::Duration{ 14809 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594553930 }, Timer::Duration{ 209871 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594578308 }, Timer::Duration{ 24378 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594614436 }, Timer::Duration{ 36128 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594633562 }, Timer::Duration{ 19126 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594647973 }, Timer::Duration{ 14411 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594665072 }, Timer::Duration{ 17099 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594705901 }, Timer::Duration{ 40829 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594727162 }, Timer::Duration{ 21261 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594742802 }, Timer::Duration{ 15640 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594761316 }, Timer::Duration{ 18514 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594776918 }, Timer::Duration{ 15602 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594797793 }, Timer::Duration{ 20875 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 594850739 }, Timer::Duration{ 52946 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595044006 }, Timer::Duration{ 193267 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595066594 }, Timer::Duration{ 22588 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595091970 }, Timer::Duration{ 25376 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595111197 }, Timer::Duration{ 19227 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595126100 }, Timer::Duration{ 14903 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595143885 }, Timer::Duration{ 17785 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595158922 }, Timer::Duration{ 15037 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595177011 }, Timer::Duration{ 18089 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595195438 }, Timer::Duration{ 18427 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595259721 }, Timer::Duration{ 64283 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595444026 }, Timer::Duration{ 184305 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595464990 }, Timer::Duration{ 20964 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595489388 }, Timer::Duration{ 24398 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595533472 }, Timer::Duration{ 44084 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595553169 }, Timer::Duration{ 19697 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595568463 }, Timer::Duration{ 15294 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595585948 }, Timer::Duration{ 17485 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595601199 }, Timer::Duration{ 15251 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595620590 }, Timer::Duration{ 19391 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595634348 }, Timer::Duration{ 13758 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595650320 }, Timer::Duration{ 15972 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595667048 }, Timer::Duration{ 16728 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595744567 }, Timer::Duration{ 77519 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595927328 }, Timer::Duration{ 182761 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595948097 }, Timer::Duration{ 20769 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 595970885 }, Timer::Duration{ 22788 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596000351 }, Timer::Duration{ 29466 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596017557 }, Timer::Duration{ 17206 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596031062 }, Timer::Duration{ 13505 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596244362 }, Timer::Duration{ 213300 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596267189 }, Timer::Duration{ 22827 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596299949 }, Timer::Duration{ 32760 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596317580 }, Timer::Duration{ 17631 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596330911 }, Timer::Duration{ 13331 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596346776 }, Timer::Duration{ 15865 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596542338 }, Timer::Duration{ 195562 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596565351 }, Timer::Duration{ 23013 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596601332 }, Timer::Duration{ 35981 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596616553 }, Timer::Duration{ 15221 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596628637 }, Timer::Duration{ 12084 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596643313 }, Timer::Duration{ 14676 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596672289 }, Timer::Duration{ 28976 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596689521 }, Timer::Duration{ 17232 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596711380 }, Timer::Duration{ 21859 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 596725004 }, Timer::Duration{ 13624 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600180063 }, Timer::Duration{ 3455059 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600203677 }, Timer::Duration{ 23614 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600211389 }, Timer::Duration{ 7712 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600220307 }, Timer::Duration{ 8918 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600227345 }, Timer::Duration{ 7038 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600233094 }, Timer::Duration{ 5749 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600238956 }, Timer::Duration{ 5862 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600244698 }, Timer::Duration{ 5742 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600280467 }, Timer::Duration{ 35769 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600290759 }, Timer::Duration{ 10292 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600298277 }, Timer::Duration{ 7518 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600304452 }, Timer::Duration{ 6175 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600312717 }, Timer::Duration{ 8265 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600320800 }, Timer::Duration{ 8083 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600357335 }, Timer::Duration{ 36535 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600526656 }, Timer::Duration{ 169321 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600540335 }, Timer::Duration{ 13679 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600552296 }, Timer::Duration{ 11961 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600560154 }, Timer::Duration{ 7858 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600597253 }, Timer::Duration{ 37099 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600606320 }, Timer::Duration{ 9067 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600612431 }, Timer::Duration{ 6111 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600619883 }, Timer::Duration{ 7452 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600627419 }, Timer::Duration{ 7536 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600633542 }, Timer::Duration{ 6123 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600824009 }, Timer::Duration{ 190467 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600837062 }, Timer::Duration{ 13053 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600850408 }, Timer::Duration{ 13346 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600858454 }, Timer::Duration{ 8046 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600879094 }, Timer::Duration{ 20640 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600899044 }, Timer::Duration{ 19950 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600905008 }, Timer::Duration{ 5964 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600911672 }, Timer::Duration{ 6664 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600918154 }, Timer::Duration{ 6482 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 600924824 }, Timer::Duration{ 6670 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601104563 }, Timer::Duration{ 179739 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601117835 }, Timer::Duration{ 13272 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601133028 }, Timer::Duration{ 15193 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601140852 }, Timer::Duration{ 7824 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601152709 }, Timer::Duration{ 11857 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601160979 }, Timer::Duration{ 8270 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601167040 }, Timer::Duration{ 6061 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601173623 }, Timer::Duration{ 6583 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601180125 }, Timer::Duration{ 6502 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601187352 }, Timer::Duration{ 7227 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601195987 }, Timer::Duration{ 8635 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601203537 }, Timer::Duration{ 7550 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601209470 }, Timer::Duration{ 5933 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601216443 }, Timer::Duration{ 6973 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601222603 }, Timer::Duration{ 6160 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601241306 }, Timer::Duration{ 18703 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601250454 }, Timer::Duration{ 9148 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601257636 }, Timer::Duration{ 7182 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601270542 }, Timer::Duration{ 12906 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601278485 }, Timer::Duration{ 7943 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601284792 }, Timer::Duration{ 6307 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601291771 }, Timer::Duration{ 6979 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601297937 }, Timer::Duration{ 6166 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601305283 }, Timer::Duration{ 7346 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601317336 }, Timer::Duration{ 12053 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601324290 }, Timer::Duration{ 6954 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601353501 }, Timer::Duration{ 29211 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601518650 }, Timer::Duration{ 165149 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601528246 }, Timer::Duration{ 9596 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601534202 }, Timer::Duration{ 5956 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601541138 }, Timer::Duration{ 6936 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 601551184 }, Timer::Duration{ 10046 }, "operator()(1111)", "Const parameter" },
			{ { timestampSeconds, 601563988 }, Timer::Duration{ 12804 }, "operator()(1099)", "Const parameter" },
			{ { timestampSeconds, 601575159 }, Timer::Duration{ 11171 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 601584046 }, Timer::Duration{ 8887 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 601591492 }, Timer::Duration{ 7446 }, "operator()(60)", "Parameter" },
			{ { timestampSeconds, 601598736 }, Timer::Duration{ 7244 }, "operator()(60)", "Parameter Recv buffer size limit(1000004) is registered. Started value: 10485760, min: 1024, max:" },
			{ { timestampSeconds, 601608086 }, Timer::Duration{ 9350 }, "operator()(1099)", "Const parameter Server state(1000005) is registered. Value: Stopped" },
			{ { timestampSeconds, 601621224 }, Timer::Duration{ 13138 }, "operator()(1111)", "Const parameter Listen IP(1000006) is registered. Value:" },
			{ { timestampSeconds, 601629915 }, Timer::Duration{ 8691 }, "operator()(1094)", "Const parameter Listen port(1000007) is registered. Value: 0" },
			{ { timestampSeconds, 602004802 }, Timer::Duration{ 374887 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 602135008 }, Timer::Duration{ 130206 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602148566 }, Timer::Duration{ 13558 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602157077 }, Timer::Duration{ 8511 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602166233 }, Timer::Duration{ 9156 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602193252 }, Timer::Duration{ 27019 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602360634 }, Timer::Duration{ 167382 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602370899 }, Timer::Duration{ 10265 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602392899 }, Timer::Duration{ 22000 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602401541 }, Timer::Duration{ 8642 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602415591 }, Timer::Duration{ 14050 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602424124 }, Timer::Duration{ 8533 }, "SetStream(1845)", "Stream id: 5 cannot be re assigned to new connection during its current state" },
			{ { timestampSeconds, 602430566 }, Timer::Duration{ 6442 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602438690 }, Timer::Duration{ 8124 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602465808 }, Timer::Duration{ 27118 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602474890 }, Timer::Duration{ 9082 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602481817 }, Timer::Duration{ 6927 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602492009 }, Timer::Duration{ 10192 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602500132 }, Timer::Duration{ 8123 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602509027 }, Timer::Duration{ 8895 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602519031 }, Timer::Duration{ 10004 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602543964 }, Timer::Duration{ 24933 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602712193 }, Timer::Duration{ 168229 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602725207 }, Timer::Duration{ 13014 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602745271 }, Timer::Duration{ 20064 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602754506 }, Timer::Duration{ 9235 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602762820 }, Timer::Duration{ 8314 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602776168 }, Timer::Duration{ 13348 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602784830 }, Timer::Duration{ 8662 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602791817 }, Timer::Duration{ 6987 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602802393 }, Timer::Duration{ 10576 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602828390 }, Timer::Duration{ 25997 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 602994374 }, Timer::Duration{ 165984 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603004446 }, Timer::Duration{ 10072 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603012829 }, Timer::Duration{ 8383 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603043081 }, Timer::Duration{ 30252 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603187933 }, Timer::Duration{ 144852 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603204598 }, Timer::Duration{ 16665 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 603212048 }, Timer::Duration{ 7450 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 614880795 }, Timer::Duration{ 11668747 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 614933890 }, Timer::Duration{ 53095 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 614952206 }, Timer::Duration{ 18316 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 614956990 }, Timer::Duration{ 4784 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 614960384 }, Timer::Duration{ 3394 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615057917 }, Timer::Duration{ 97533 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 615156543 }, Timer::Duration{ 98626 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615174069 }, Timer::Duration{ 17526 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615335517 }, Timer::Duration{ 161448 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615340159 }, Timer::Duration{ 4642 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615497282 }, Timer::Duration{ 157123 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615501549 }, Timer::Duration{ 4267 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615505089 }, Timer::Duration{ 3540 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615704215 }, Timer::Duration{ 199126 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615709471 }, Timer::Duration{ 5256 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615713597 }, Timer::Duration{ 4126 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615717245 }, Timer::Duration{ 3648 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615722139 }, Timer::Duration{ 4894 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615725776 }, Timer::Duration{ 3637 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615729300 }, Timer::Duration{ 3524 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615744154 }, Timer::Duration{ 14854 }, "HandleRunRequest(867)", "Parameters are valid, set state to Running" },
			{ { timestampSeconds, 615776262 }, Timer::Duration{ 32108 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 615849672 }, Timer::Duration{ 73410 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615858808 }, Timer::Duration{ 9136 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 615873713 }, Timer::Duration{ 14905 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616032445 }, Timer::Duration{ 158732 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616042229 }, Timer::Duration{ 9784 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616045728 }, Timer::Duration{ 3499 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616049259 }, Timer::Duration{ 3531 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616052554 }, Timer::Duration{ 3295 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616200479 }, Timer::Duration{ 147925 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616217301 }, Timer::Duration{ 16822 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616221695 }, Timer::Duration{ 4394 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616225480 }, Timer::Duration{ 3785 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616229616 }, Timer::Duration{ 4136 }, "HandleRunRequest(867)", "Parameters are valid, set state to Running" },
			{ { timestampSeconds, 616265486 }, Timer::Duration{ 35870 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 616306848 }, Timer::Duration{ 41362 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616315224 }, Timer::Duration{ 8376 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616331662 }, Timer::Duration{ 16438 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616491743 }, Timer::Duration{ 160081 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616496890 }, Timer::Duration{ 5147 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616500548 }, Timer::Duration{ 3658 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616508640 }, Timer::Duration{ 8092 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616512729 }, Timer::Duration{ 4089 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616516350 }, Timer::Duration{ 3621 }, "SetConnectionData(2139)", "Reject attempt to set connection data as nullptr to stream id:" },
			{ { timestampSeconds, 616520200 }, Timer::Duration{ 3850 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616524043 }, Timer::Duration{ 3843 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616528337 }, Timer::Duration{ 4294 }, "AssertImpl(406)", "PASSED:" },
			{ { timestampSeconds, 616532326 }, Timer::Duration{ 3989 }, "AssertImpl(406)", "PASSED: Distributor" },
			{ { timestampSeconds, 616536192 }, Timer::Duration{ 3866 }, "AssertImpl(406)", "PASSED: Distributor2 does not have unhandled actions. 182 ns" },
			{ { timestampSeconds, 616539527 }, Timer::Duration{ 3335 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616543122 }, Timer::Duration{ 3595 }, "Stop(1004)", "Server is stopping" },
			{ { timestampSeconds, 616573645 }, Timer::Duration{ 30523 }, "Close(1441)", "Income connection is closed, id:" },
			{ { timestampSeconds, 616579275 }, Timer::Duration{ 5630 }, "Stop(1036)", "Connections are closed" },
			{ { timestampSeconds, 616600860 }, Timer::Duration{ 21585 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616605327 }, Timer::Duration{ 4467 }, "Stop(1004)", "Server is stopping" },
			{ { timestampSeconds, 616661663 }, Timer::Duration{ 56336 }, "Close(1441)", "Income connection is closed, id: 9, 127.0.0.1:32191. Active connections counter: 0" },
			{ { timestampSeconds, 616666650 }, Timer::Duration{ 4987 }, "Stop(1036)", "Connections are closed" },
			{ { timestampSeconds, 616765417 }, Timer::Duration{ 98767 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616769460 }, Timer::Duration{ 4043 }, "Stop(1004)", "Server is stopping" },
			{ { timestampSeconds, 616811492 }, Timer::Duration{ 42032 }, "Stop(1036)", "Connections are closed" },
			{ { timestampSeconds, 616832954 }, Timer::Duration{ 21462 }, "~Test(210)", "All assertions counter: 244, passed: 244. Passed, elapsed wall time: 24217739 ns" },
		}, { timestampSeconds, 590672682 }, { timestampSeconds, 616832954 } },
		{ 1061194, {
			{ { timestampSeconds, 591405470 }, Timer::Duration{ 0 }, "Start(908)", "Starting server on 127.0.0.1:" },
			{ { timestampSeconds, 591549727 }, Timer::Duration{ 144257 }, "Start(942)", "Successfully server start" },
			{ { timestampSeconds, 592511294 }, Timer::Duration{ 961567 }, "RegisterConnectionFromIp(1491)", "Connection is allowed, ip: 127.0.0.1, connection id:" },
			{ { timestampSeconds, 592571029 }, Timer::Duration{ 59735 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 615074133 }, Timer::Duration{ 22503104 }, "RegisterConnectionFromIp(1491)", "Connection is allowed, ip: 127.0.0.1, connection id:" },
			{ { timestampSeconds, 615093272 }, Timer::Duration{ 19139 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 615808323 }, Timer::Duration{ 715051 }, "RegisterConnectionFromIp(1491)", "Connection is allowed, ip: 127.0.0.1, connection id:" },
			{ { timestampSeconds, 615844070 }, Timer::Duration{ 35747 }, "CreatePthread(1308)", "New" },
			{ { timestampSeconds, 616272605 }, Timer::Duration{ 428535 }, "RegisterConnectionFromIp(1491)", "Connection is allowed, ip: 127.0.0.1, connection id: 9. Connections per ip: 1" },
			{ { timestampSeconds, 616277018 }, Timer::Duration{ 4413 }, "CreatePthread(1308)", "New Income connection id: 9" },
		}, { timestampSeconds, 591405470 }, { timestampSeconds, 616277018 } },
		{ 1061195, {
			{ { timestampSeconds, 592031001 }, Timer::Duration{ 0 }, "Start(908)", "Starting server on 127.0.0.1:" },
			{ { timestampSeconds, 592152637 }, Timer::Duration{ 121636 }, "Start(942)", "Successfully server start" },
		}, { timestampSeconds, 592031001 }, { timestampSeconds, 592152637 } },
		{ 1061196, {
			{ { timestampSeconds, 603254236 }, Timer::Duration{ 0 }, "Recv(719)", "Socket is closed by other side, connection id:" },
			{ { timestampSeconds, 603311268 }, Timer::Duration{ 57032 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 603362037 }, Timer::Duration{ 50769 }, "Close(1401)", "Outcome connection is closed, id:" },
		}, { timestampSeconds, 603254236 }, { timestampSeconds, 603362037 } },
		{ 1061197, {
			{ { timestampSeconds, 603285621 }, Timer::Duration{ 0 }, "Close(1441)", "Income connection is closed, id:" },
		}, { timestampSeconds, 603285621 }, { timestampSeconds, 603285621 } },
		{ 1061198, {
			{ { timestampSeconds, 601779212 }, Timer::Duration{ 0 }, "Start(908)", "Starting server on 127.0.0.1:8713" },
			{ { timestampSeconds, 601848120 }, Timer::Duration{ 68908 }, "Start(942)", "Successfully server start" },
			{ { timestampSeconds, 602062306 }, Timer::Duration{ 214186 }, "RegisterConnectionFromIp(1491)", "Connection is allowed, ip: 127.0.0.1, connection id:" },
			{ { timestampSeconds, 602097639 }, Timer::Duration{ 35333 }, "CreatePthread(1308)", "New" },
		}, { timestampSeconds, 601779212 }, { timestampSeconds, 602097639 } },
		{ 1061199, {
			{ { timestampSeconds, 616611681 }, Timer::Duration{ 0 }, "Recv(719)", "Socket is closed by other side, connection id:" },
			{ { timestampSeconds, 616670874 }, Timer::Duration{ 59193 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616713972 }, Timer::Duration{ 43098 }, "Close(1401)", "Outcome connection is closed, id:" },
		}, { timestampSeconds, 616611681 }, { timestampSeconds, 616713972 } },
		{ 1061201, {
			{ { timestampSeconds, 615518335 }, Timer::Duration{ 0 }, "Recv(719)", "Socket is closed by other side, connection id:" },
			{ { timestampSeconds, 615589579 }, Timer::Duration{ 71244 }, "Close(1401)", "Outcome connection is closed, id:" },
		}, { timestampSeconds, 615518335 }, { timestampSeconds, 615589579 } },
		{ 1061202, {
			{ { timestampSeconds, 615611382 }, Timer::Duration{ 0 }, "Close(1441)", "Income connection is closed, id:" },
		}, { timestampSeconds, 615611382 }, { timestampSeconds, 615611382 } },
		{ 1061203, {
			{ { timestampSeconds, 616140978 }, Timer::Duration{ 0 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616155653 }, Timer::Duration{ 14675 }, "Close(1401)", "Outcome connection is closed, id:" },
		}, { timestampSeconds, 616140978 }, { timestampSeconds, 616155653 } },
		{ 1061204, {
			{ { timestampSeconds, 616065266 }, Timer::Duration{ 0 }, "Recv(719)", "Socket is closed by other side, connection id:" },
			{ { timestampSeconds, 616126649 }, Timer::Duration{ 61383 }, "Close(1441)", "Income connection is closed, id:" },
		}, { timestampSeconds, 616065266 }, { timestampSeconds, 616126649 } },
		{ 1061205, {
			{ { timestampSeconds, 616630609 }, Timer::Duration{ 0 }, "Recv(719)", "Socket is closed by other side, connection id: 8" },
			{ { timestampSeconds, 616745738 }, Timer::Duration{ 115129 }, "HandlePauseRequest(869)", "Set state to Paused" },
			{ { timestampSeconds, 616796571 }, Timer::Duration{ 50833 }, "Close(1401)", "Outcome connection is closed, id: 8, 127.0.0.1:32191, do reconnection: false. Active connections counter: 0" },
		}, { timestampSeconds, 616630609 }, { timestampSeconds, 616796571 } },
	}};
	// clang-format on

	uint64_t index{};
	for (const auto& [pthreadId, branchView] : branchViews) {
		const auto& expectedEntries{ branchTestData[index].entities };
		const auto entriesSize{ branchView.GetEntries().size() };
		RETURN_IF_FALSE(t.Assert(entriesSize, expectedEntries.size(),
			std::format("Branch view №{} contains expected number of entries", index)));
		RETURN_IF_FALSE(t.Assert(
			pthreadId, branchView.GetPthreadId(), std::format("Branch view №{} has expected pthread ID", index)));
		RETURN_IF_FALSE(t.Assert(
			pthreadId, branchTestData[index].pthreadId, std::format("Branch view №{} has expected pthread ID", index)));
		RETURN_IF_FALSE(t.Assert(branchView.GetMinTimestamp(), branchTestData[index].minTimestamp,
			std::format("Branch view №{} has expected minimum timestamp", index)));
		RETURN_IF_FALSE(t.Assert(branchView.GetMaxTimestamp(), branchTestData[index].maxTimestamp,
			std::format("Branch view №{} has expected maximum timestamp", index)));

		for (uint64_t entryIndex{}; entryIndex < entriesSize; ++entryIndex) {
			const auto& entry{ branchView.GetEntries()[entryIndex] };
			const auto& testData{ expectedEntries[entryIndex] };

			RETURN_IF_FALSE(t.Assert(entry->GetTimestamp(), testData.timestamp,
				std::format("Entry №{} has expected timestamp", entryIndex)));
			RETURN_IF_FALSE(t.Assert(
				entry->GetDuration(), testData.duration, std::format("Entry №{} has expected duration", entryIndex)));
			RETURN_IF_FALSE(t.Assert(entry->GetFunctionNameAndLine(), testData.functionAndLine,
				std::format("Entry №{} has expected function and line", entryIndex)));
			RETURN_IF_FALSE(
				t.Assert(entry->GetText(), testData.text, std::format("Entry №{} has expected text", entryIndex)));
		}

		++index;
	}

	logAnalyzer.Print();

	{
		const Timer earliest{ timestampSeconds, 10 };
		const Timer latest{ timestampSeconds, 30 };
		std::array<MSAPI::LogAnalyzer::Tree::Entry, 4> entries{ {
			{ { timestampSeconds, 20 }, "Test(1)", "First entry" },
			{ earliest, "Test(1)", "Earliest entry" },
			{ latest, "Test(1)", "Latest entry" },
			{ { timestampSeconds, 25 }, "Test(1)", "Last entry" },
		} };
		MSAPI::LogAnalyzer::Tree::BranchView branchView{ 1 };
		RETURN_IF_FALSE(t.Assert(branchView.GetMinTimestamp().Empty(), true, "Empty branch has no minimum timestamp"));
		RETURN_IF_FALSE(t.Assert(branchView.GetMaxTimestamp().Empty(), true, "Empty branch has no maximum timestamp"));

		for (auto& entry : entries) {
			branchView.AddEntry(&entry);
		}

		RETURN_IF_FALSE(
			t.Assert(branchView.GetMinTimestamp(), earliest, "Out-of-order branch has the earliest timestamp"));
		RETURN_IF_FALSE(t.Assert(branchView.GetMaxTimestamp(), latest, "Out-of-order branch has the latest timestamp"));
	}

	{
		using PatternsT = MSAPI::SequencePatterns<uint32_t, 8>;
		constexpr std::array<uint32_t, 20> probes{ 1, 1, 1, 1, 1, 1, 2, 3, 4, 2, 3, 2, 3, 4, 1, 2, 1, 2, 3, 4 };
		PatternsT patterns;
		RETURN_IF_FALSE(t.Assert(patterns.AddRun(std::views::single(probes)), true, "Index the twenty-probe sequence"));
		RETURN_IF_FALSE(t.Assert(patterns.GetGapCount(), 19, "All adjacent gaps survive repetition folding"));
		const auto* loop{ patterns.Find({ 1, 1 }) };
		RETURN_IF_FALSE(
			t.Assert(loop != nullptr && loop->GetOccurrences() == 5, true, "Six probes contain five self-transitions"));
		const auto* pair{ patterns.Find({ 2, 3 }) };
		RETURN_IF_FALSE(t.Assert(pair != nullptr && pair->GetOccurrences() == 4 && pair->GetChildren().size() == 2,
			true, "A shared transition retains both continuations"));
		const auto* frequent{ patterns.Find({ 2, 3, 4 }) };
		const auto* rare{ patterns.Find({ 2, 3, 2 }) };
		RETURN_IF_FALSE(t.Assert(frequent != nullptr && frequent->GetOccurrences() == 3 && frequent->GetEndCount() == 1
				&& rare != nullptr && rare->GetOccurrences() == 1,
			true, "Rare paths and real sequence ends stay observable"));

		std::vector<uint64_t> contexts;
		uint64_t gaps{};
		bool ordered{ true };
		const bool replayed{ patterns.ForEachGap(probes, /*minimumOccurrences=*/2,
			[&gaps, &contexts, &ordered, &probes](const uint64_t index, const uint64_t length, const auto* node) {
				++gaps;
				ordered = ordered && index == gaps && node != nullptr && length <= index + 1;
				if (probes[index - 1] == 2 && probes[index] == 3) {
					contexts.push_back(length);
				}
			}) };
		RETURN_IF_FALSE(t.Assert(
			replayed && ordered && gaps == patterns.GetGapCount(), true, "Replay assigns each original gap once"));
		RETURN_IF_FALSE(t.Assert(
			contexts == std::vector<uint64_t>{ 3, 2, 2, 3 }, true, "Only repeated histories extend the closing pair"));

		std::vector<uint32_t> expanded;
		const bool visited{ patterns.ForEachBlock(probes,
			[&probes, &expanded](
				const uint64_t depth, const uint64_t start, const uint64_t period, const uint64_t copies) {
				if (depth == 0) {
					for (uint64_t copy{}; copy < copies; ++copy) {
						const auto block{ std::span{ probes }.subspan(start, period) };
						expanded.append_range(block);
					}
				}
			}) };
		RETURN_IF_FALSE(t.Assert(visited && std::ranges::equal(expanded, probes), true,
			"Expanding the outline restores the exact sequence"));
		std::ostringstream example;
		RETURN_IF_FALSE(t.Assert(PatternsT::PrintSequence(probes, example)
				&& example.str()
					== "1 x5\n1\n  2\n    3\n    4\n  Block x2\n    2\n    3\n  4\nBlock x2\n  1\n  2\n3\n4\n",
			true, "Repeated openings delimit nested routes while the final probes remain siblings"));

		const auto outline{ [](const std::string_view sequence) {
			std::ostringstream out;
			if (!MSAPI::SequencePatterns<char, 8>::PrintSequence(sequence, out)) {
				return std::string{ "Output failed" };
			}
			return std::move(out).str();
		} };
		RETURN_IF_FALSE(t.Assert(outline("ABCD") == "A\nB\nC\nD\n", true, "A linear tail creates no inferred callers"));
		RETURN_IF_FALSE(t.Assert(outline("AAAAAA") == "A x6\n", true, "A run uses the shortest repeating period"));
		RETURN_IF_FALSE(t.Assert(outline("ABABA") == "Block x2\n  A\n  B\nA\n", true, "Partial copies remain flat"));
		RETURN_IF_FALSE(t.Assert(outline("ABCABDABG") == "A\n  B\n  C\nA\n  B\n  D\nA\nB\nG\n", true,
			"Only routes with an observed return and diverging continuation are indented"));
		RETURN_IF_FALSE(t.Assert(outline("ABCAB") == "A\nB\nC\nA\nB\n" && outline("ABCAQ") == "A\nB\nC\nA\nQ\n", true,
			"A truncated repeat or a single recurring identifier leaves the sequence flat"));
		RETURN_IF_FALSE(t.Assert(outline("ABCDEFGHIJABX") == "A\nB\nC\nD\nE\nF\nG\nH\nI\nJ\nA\nB\nX\n", true,
			"Distant recurrences beyond the configured window cannot open a route"));
		RETURN_IF_FALSE(t.Assert(outline("ABCCDBCCDE") == "A\nBlock x2\n  B\n  C x2\n  D\nE\n", true,
			"Nested repetitions preserve the unmatched tail at its original depth"));
		RETURN_IF_FALSE(t.Assert(outline("").empty(), true, "An empty sequence has no blocks"));
	}

	{
		using PatternsT = MSAPI::SequencePatterns<char, 8>;
		constexpr std::array<std::string_view, 3> first{ "ABCD", "ABCE", "" };
		constexpr std::array<std::string_view, 2> second{ "XBCD", "ABC" };
		PatternsT direct;
		PatternsT merged;
		PatternsT partial;
		RETURN_IF_FALSE(t.Assert(direct.AddRun(first) && direct.AddRun(second), true, "Index two runs directly"));
		RETURN_IF_FALSE(t.Assert(merged.AddRun(second) && partial.AddRun(first) && merged.Merge(partial), true,
			"Merge independent indexes in the opposite order"));
		std::ostringstream directReport;
		std::ostringstream mergedReport;
		RETURN_IF_FALSE(t.Assert(
			direct.Print(directReport) && merged.Print(mergedReport) && directReport.str() == mergedReport.str(), true,
			"Merged and direct evidence agree"));
		RETURN_IF_FALSE(
			t.Assert(merged.GetRunCount() == 2 && merged.GetSequenceCount() == 4 && merged.GetGapCount() == 11, true,
				"Empty sequences contribute no history or gaps"));
		const auto* path{ merged.Find({ 'A', 'B', 'C' }) };
		RETURN_IF_FALSE(t.Assert(path != nullptr && path->GetOccurrences() == 3 && path->GetRunCount() == 2
				&& path->GetSequenceCount() == 3 && path->GetEndCount() == 1,
			true, "Coverage counts distinguish runs and branches"));
		RETURN_IF_FALSE(t.Assert(merged.Find({ 'D', 'A' }) == nullptr && merged.Find({ 'E', 'X' }) == nullptr
				&& merged.Find({ 'X', 'B', 'C', 'E' }) == nullptr,
			true, "No cross-boundary or invented variant is present"));
		RETURN_IF_FALSE(t.Assert(merged.Merge(merged), false, "A self-merge cannot duplicate evidence"));
		const auto* fullPath{ merged.Find({ 'A', 'B', 'C', 'D' }) };
		RETURN_IF_FALSE(t.Assert(fullPath != nullptr && fullPath->GetEndCount() == 1, true,
			"Merge retains complete paths beyond the printed transition table"));
		RETURN_IF_FALSE(t.Assert(merged.AddRun(second) && path->GetSequenceCount() == 4 && path->GetRunCount() == 3,
			true, "Subsequent runs update coverage after a merge"));
		uint64_t unknown{};
		const bool replayed{ merged.ForEachGap(std::string_view{ "ABXC" }, /*minimumOccurrences=*/2,
			[&unknown](const uint64_t, const uint64_t, const auto* node) {
				if (node == nullptr) {
					++unknown;
				}
			}) };
		RETURN_IF_FALSE(t.Assert(replayed && unknown == 2, true, "Unseen transitions remain explicit during replay"));
	}

	{
		const auto branch{ branchViews.find(1061194) };
		RETURN_IF_FALSE(t.Assert(branch != branchViews.end(), true, "The repeated connection sequence exists"));
		const auto local{ branch->second.AnalyzePatterns() };
		const auto filePatterns{ views.front().AnalyzePatterns() };
		const auto scenario{ logAnalyzer.AnalyzePatterns() };
		RETURN_IF_FALSE(t.Assert(local && filePatterns && scenario, true, "All three scopes produce a pattern index"));
		RETURN_IF_FALSE(
			t.Assert(local->GetGapCount() == 9 && filePatterns->GetGapCount() == 314 && scenario->GetGapCount() == 314,
				true, "Every branch excludes its own first probe"));
		const auto* connections{ scenario->Find({ "RegisterConnectionFromIp(1491)", "CreatePthread(1308)" }) };
		RETURN_IF_FALSE(t.Assert(connections != nullptr && connections->GetOccurrences() == 5
				&& connections->GetSequenceCount() == 2 && connections->GetRunCount() == 1,
			true, "One run contains five connections across two branches"));
		std::ostringstream outline;
		RETURN_IF_FALSE(t.Assert(branch->second.PrintPatterns(outline)
				&& outline.str()
					== "Start(908)\nStart(942)\nBlock x4\n  RegisterConnectionFromIp(1491)\n  CreatePthread(1308)\n",
			true, "The real connection loop folds into four copies after a flat startup"));
		std::ostringstream fileReport;
		RETURN_IF_FALSE(t.Assert(views.front().PrintPatterns(fileReport)
				&& fileReport.str().starts_with("Runs: 1, Sequences: 12, Gaps: 314\n"),
			true, "File output includes all independent threads"));
		uint64_t measured{};
		const bool replayed{ scenario->ForEachGap(branch->second.GetProbes(), /*minimumOccurrences=*/2,
			[&measured, &branch](const uint64_t closingIndex, const uint64_t, const auto*) {
				measured
					+= static_cast<uint64_t>(branch->second.GetEntries()[closingIndex]->GetDuration().GetNanoseconds());
			}) };
		RETURN_IF_FALSE(t.Assert(
			replayed && measured == 24'871'548, true, "Replayed probes reference all nine original durations"));

		const auto& graph{ branch->second.GetAnalytics() };
		const auto& repeats{ graph.GetRepeats() };
		RETURN_IF_FALSE(t.Assert(repeats.size() == 1 && repeats.begin()->second.GetRepetitions().contains(4)
				&& repeats.begin()->second.GetDurations().GetSampleCount() == 1
				&& repeats.begin()->second.GetDurations().GetPercentiles().front() == 23'765'724,
			true, "Four connection pairs span the first registration through the last thread creation"));
		const auto back{ graph.GetRows().find(repeats.begin()->first) };
		RETURN_IF_FALSE(t.Assert(back != graph.GetRows().end() && back->second.GetSampleCount() == 3
				&& back->second.GetPercentiles().front() == 715'051 && graph.GetSampleCount() == 9,
			true, "Three returns connect the four copies without counting the block span as a gap"));
	}

	{
		// Five assertions follow SetConnectionData on this thread. Other runs at the same site enter elsewhere.
		constexpr std::string_view loop{ "SetConnectionData(2139) -> AssertImpl(406) -> AssertImpl(406)" };
		const auto& graph{ logAnalyzer.GetAnalytics() };
		const auto singleGap{ [&graph](const std::string_view transition, const int64_t expected) {
			return std::ranges::any_of(graph.GetRows(), [transition, expected](const auto& row) {
				return row.first.ends_with(transition) && row.second.GetSampleCount() == 1
					&& row.second.GetPercentiles().front() == expected;
			});
		} };
		RETURN_IF_FALSE(t.Assert(singleGap("SetConnectionData(2139) -> AssertImpl(406)", 3'850)
				&& singleGap("AssertImpl(406) -> HandlePauseRequest(869)", 3'335),
			true, "Entry and exit remain separate edges around the assertion loop"));
		const auto edge{ graph.GetRows().find(loop) };
		constexpr std::array<int64_t, 6> expected{ 3'928, 4'065, 4'203, 4'248, 4'276, 4'285 };
		RETURN_IF_FALSE(t.Assert(edge != graph.GetRows().end() && edge->second.GetSampleCount() == 4
				&& edge->second.GetPercentiles() == expected,
			true, "A self-loop pools only the four consecutive assertion gaps in its own context"));
		const auto run{ graph.GetRepeats().find(loop) };
		RETURN_IF_FALSE(t.Assert(run != graph.GetRepeats().end() && run->second.GetRepetitions().size() == 1
				&& run->second.GetRepetitions().contains(5) && run->second.GetDurations().GetSampleCount() == 1
				&& run->second.GetDurations().GetPercentiles().front() == 15'992,
			true, "The five-probe span excludes the incoming and outgoing measurements"));
		uint64_t gaps{};
		for (const auto& row : graph.GetRows() | std::views::values) {
			gaps += row.GetSampleCount();
		}
		RETURN_IF_FALSE(t.Assert(gaps == 314 && gaps == graph.GetSampleCount(), true,
			"Every original gap belongs to exactly one graph edge"));
		std::ostringstream report;
		RETURN_IF_FALSE(t.Assert(logAnalyzer.Print(report) && report.view().contains("↻")
				&& report.view().contains("Span") && report.view().contains("15'992") && !report.view().contains(loop),
			true, "The report marks loop edges and spans without repeating the full context"));
		std::ostringstream dot;
		RETURN_IF_FALSE(t.Assert(graph.PrintDot(dot) && dot.view().contains("digraph")
				&& dot.view().contains("AssertImpl(406)") && dot.view().contains(" -> "),
			true, "The exported directed graph contains probe labels and edges"));
	}

	{
		// A repeated thread ID in a different file starts an independent sequence.
		constexpr std::string_view secondRun{
			"# 2026-12-09 01:13:49.000000010 INFO     1061194 MissingSeparator\n"
			"# 2026-12-09 01:13:51.000000010 INFO     1061194 RegisterConnectionFromIp(1491) Connected.\n"
			"# 2026-12-09 01:13:51.000000020 INFO     1061194 CreatePthread(1308) Created.\n"
		};
		const std::string runPath{ path + "second.log" };
		IO::FileGuard run{ std::string_view{ runPath }, O_CREAT | O_WRONLY | O_TRUNC, 0600 };
		RETURN_IF_FALSE(t.Assert(run.value != -1
				&& write(run.value, secondRun.data(), secondRun.size()) == static_cast<int64_t>(secondRun.size()),
			true, "Write a second run"));
		MSAPI::LogAnalyzer analyzer;
		RETURN_IF_FALSE(
			t.Assert(analyzer.AnalyzePatterns().has_value(), false, "An unconstructed analyzer has no evidence"));
		SString<512> directory;
		RETURN_IF_FALSE(t.Assert(directory.Copy(path) && analyzer.Construct</*BufferSize=*/1024>(directory), true,
			"Parse both independent files"));
		const auto combined{ analyzer.AnalyzePatterns() };
		RETURN_IF_FALSE(t.Assert(combined && combined->GetRunCount() == 2 && combined->GetSequenceCount() == 13
				&& combined->GetGapCount() == 315,
			true, "A scenario never joins separate runs"));
		std::ostringstream scenarioReport;
		RETURN_IF_FALSE(t.Assert(analyzer.PrintPatterns(scenarioReport)
				&& scenarioReport.str().starts_with("Runs: 2, Sequences: 13, Gaps: 315\n"),
			true, "Scenario output pools both files"));
		for (const auto& tree : analyzer.GetTrees()) {
			if (tree.GetPath() == runPath) {
				RETURN_IF_FALSE(t.Assert(
					tree.GetMinTimestamp(), Timer{ timestampSeconds + 1, 10 }, "Invalid lines cannot extend the run"));
				RETURN_IF_FALSE(t.Assert(tree.GetMaxTimestamp(), Timer{ timestampSeconds + 1, 20 },
					"The final accepted probe ends the run"));
			}
		}
		const auto* connection{ combined->Find({ "RegisterConnectionFromIp(1491)", "CreatePthread(1308)" }) };
		RETURN_IF_FALSE(
			t.Assert(connection != nullptr && connection->GetOccurrences() == 6 && connection->GetRunCount() == 2, true,
				"Scenario evidence includes the repeated thread ID from both files"));
		RETURN_IF_FALSE(
			t.Assert(analyzer.Construct</*BufferSize=*/1024>(ssTestLogPath) && analyzer.GetTrees().size() == 1, true,
				"Reloading a scenario discards previous files"));
		RETURN_IF_FALSE(t.Assert(connection->GetOccurrences(), 6, "The owned pattern index outlives parsed entries"));
	}

	{
		// A B C occurs once per file. X B C has two threads in the first file and one in the second.
		// Their last gaps must stay separate even though both routes end with B C.
		constexpr std::string_view firstRun{ "# 2026-12-09 01:13:50.000000100 INFO     1061194 A(1) Probe.\n"
											 "# 2026-12-09 01:13:50.000000200 INFO     1061195 X(4) Probe.\n"
											 "# 2026-12-09 01:13:50.000000300 INFO     1061196 X(4) Probe.\n"
											 "# 2026-12-09 01:13:50.000000110 INFO     1061194 B(2) Probe.\n"
											 "# 2026-12-09 01:13:50.000000210 INFO     1061195 B(2) Probe.\n"
											 "# 2026-12-09 01:13:50.000000310 INFO     1061196 B(2) Probe.\n"
											 "# 2026-12-09 01:13:50.001838419 INFO     1061194 C(3) Probe.\n"
											 "# 2026-12-09 01:13:50.000000110 INFO     1061195 C(3) Probe.\n"
											 "# 2026-12-09 01:13:50.000000310 INFO     1061196 C(3) Probe.\n"
											 "# 2026-12-09 01:13:50.000000510 INFO     1061197 B(2) Probe.\n" };
		constexpr std::string_view secondRun{ "# 2026-12-09 01:13:51.000000100 INFO     1061194 A(1) Probe.\n"
											  "# 2026-12-09 01:13:51.000000110 INFO     1061194 B(2) Probe.\n"
											  "# 2026-12-09 01:13:51.001838420 INFO     1061194 C(3) Probe.\n"
											  "# 2026-12-09 01:13:51.000000200 INFO     1061195 X(4) Probe.\n"
											  "# 2026-12-09 01:13:51.000000210 INFO     1061195 B(2) Probe.\n"
											  "# 2026-12-09 01:13:51.000000310 INFO     1061195 C(3) Probe.\n" };
		const std::string runs{ path + "analytics/" };
		RETURN_IF_FALSE((IO::CreateDir</*Mode=*/0755, /*Buffer=*/512>(std::string_view{ runs })));
		const auto writeRun{ [](const std::string_view name, const std::string_view data) {
			IO::FileGuard output{ name, O_CREAT | O_WRONLY | O_TRUNC, 0600 };
			return output.value != -1
				&& write(output.value, data.data(), data.size()) == static_cast<int64_t>(data.size());
		} };
		const std::string firstFile{ runs + "first.log" };
		const std::string secondFile{ runs + "second.log" };
		RETURN_IF_FALSE(t.Assert(writeRun(firstFile, firstRun) && writeRun(secondFile, secondRun), true,
			"Write two runs with interleaved threads and distinct histories"));
		SString<512> directory;
		MSAPI::LogAnalyzer analyzer;
		RETURN_IF_FALSE(t.Assert(directory.Copy(runs) && analyzer.Construct</*BufferSize=*/1024>(directory)
				&& analyzer.GetTrees().size() == 2,
			true, "Finalize both runs together"));

		using ValuesT = std::array<int64_t, 6>;
		constexpr char fromA[]{ "A(1) -> B(2) -> C(3)" };
		constexpr char fromX[]{ "X(4) -> B(2) -> C(3)" };
		const auto hasRow{ [](const auto& scope, const char* context, const uint64_t count, const ValuesT& expected) {
			const auto& rows{ scope.GetAnalytics().GetRows() };
			const auto row{ rows.find(context) };
			return row != rows.end() && row->second.GetSampleCount() == count
				&& row->second.GetPercentiles() == expected;
		} };
		const auto& scenario{ analyzer.GetAnalytics() };
		RETURN_IF_FALSE(t.Assert(scenario.GetSampleCount() == 10 && scenario.GetNegativeCount() == 1
				&& scenario.GetRows().size() == 4 && !scenario.GetRows().contains("B(2) -> C(3)"),
			true, "Every gap belongs to one context, including zero and negative gaps"));
		RETURN_IF_FALSE(
			t.Assert(hasRow(analyzer, fromA, 2, { 1'838'310, 1'838'310, 1'838'310, 1'838'310, 1'838'310, 1'838'310 }),
				true, "The half-nanosecond median rounds upward"));
		RETURN_IF_FALSE(t.Assert(hasRow(analyzer, fromX, 3, { 0, 50, 80, 90, 96, 98 }), true,
			"Scenario percentiles interpolate pooled samples of minus 100, zero and 100 nanoseconds"));
		const auto first{ std::ranges::find_if(
			analyzer.GetTrees(), [&firstFile](const auto& tree) { return tree.GetPath() == firstFile; }) };
		RETURN_IF_FALSE(t.Assert(first != analyzer.GetTrees().end() && first->GetAnalytics().GetSampleCount() == 6
				&& hasRow(*first, fromX, 2, { -50, -25, -10, -5, -2, -1 }),
			true, "The first file combines thread samples without joining threads"));
		const auto& branches{ first->GetBranchViews() };
		const auto branch{ branches.find(1061194) };
		const auto singleton{ branches.find(1061197) };
		RETURN_IF_FALSE(t.Assert(singleton != branches.end() && singleton->second.GetAnalytics().GetRows().empty(),
			true, "A single probe contributes no samples"));
		constexpr ValuesT oneGap{ 1'838'309, 1'838'309, 1'838'309, 1'838'309, 1'838'309, 1'838'309 };
		RETURN_IF_FALSE(t.Assert(branch != branches.end() && branch->second.GetAnalytics().GetSampleCount() == 2
				&& hasRow(branch->second, fromA, 1, oneGap) && hasRow(*first, fromA, 1, oneGap),
			true, "A route confirmed across files uses the same context in branch and file results"));

		std::ostringstream report;
		std::ostringstream repeated;
		RETURN_IF_FALSE(t.Assert(analyzer.Print(report) && analyzer.Print(repeated) && report.view() == repeated.view()
				&& report.view().contains("X(4)") && report.view().contains("1'838'310")
				&& report.view().contains(
					"Min timestamp: 2026-12-09 01:13:50.000000100, Max timestamp: 2026-12-09 01:13:51.001838420"),
			true, "Repeated scenario reports preserve contexts and grouped nanoseconds"));
		std::ostream failed{ nullptr };
		RETURN_IF_FALSE(t.Assert(
			!analyzer.Print(failed) && !scenario.PrintDot(failed) && analyzer.GetAnalytics().GetSampleCount() == 10,
			true, "A failed write leaves the cached report intact"));
		std::ostringstream branchReport;
		std::ostringstream treeReport;
		RETURN_IF_FALSE(t.Assert(branch->second.Print(branchReport) && first->Print(treeReport)
				&& branchReport.view().contains("A(1)") && !branchReport.view().contains("X(4)")
				&& treeReport.view().contains("X(4)"),
			true, "Branch and file reports use their own samples"));

		SString<512> singleFile;
		constexpr ValuesT secondA{ 1'838'310, 1'838'310, 1'838'310, 1'838'310, 1'838'310, 1'838'310 };
		constexpr ValuesT secondX{ 100, 100, 100, 100, 100, 100 };
		RETURN_IF_FALSE(t.Assert(singleFile.Copy(secondFile) && analyzer.Construct</*BufferSize=*/1024>(singleFile)
				&& analyzer.GetAnalytics().GetSampleCount() == 4 && analyzer.GetAnalytics().GetNegativeCount() == 0
				&& hasRow(analyzer, fromA, 1, secondA) && hasRow(analyzer, fromX, 1, secondX),
			true, "Reloading one file keeps distinct incoming paths even when each occurs only once"));
		MSAPI::LogAnalyzer::Tree standalone;
		RETURN_IF_FALSE(t.Assert(standalone.Construct</*BufferSize=*/1024>(singleFile)
				&& standalone.GetPatterns().GetRunCount() == 1 && standalone.GetPatterns().GetGapCount() == 4
				&& hasRow(standalone, fromA, 1, secondA) && hasRow(standalone, fromX, 1, secondX),
			true, "A standalone tree selects contexts from its own threads"));
		standalone.Clear();
		RETURN_IF_FALSE(t.Assert(standalone.IsEmpty() && standalone.GetPatterns().GetRunCount() == 0
				&& standalone.GetAnalytics().GetRows().empty(),
			true, "Clearing a file removes its patterns and duration tables"));
		// Each character is a probe one nanosecond after the previous one in the same thread.
		std::string nested;
		const auto appendSequence{ [&nested](const uint64_t thread, const std::string_view sequence) {
			uint64_t time{};
			for (const char probe : sequence) {
				nested += std::format("# 2026-12-09 01:13:52.{:09} INFO     {} {}(1) Probe.\n", ++time, thread, probe);
			}
		} };
		appendSequence(1061194, "ABCDABCDQEFEFQEG");
		appendSequence(1061195, "XABABCXABABC");
		appendSequence(1061196, "ACDEACDE");
		appendSequence(1061197, "ABDEABDE");
		appendSequence(1061198, "SBBBBBT");
		appendSequence(1061199, "SBBBBBBBBBBBT");
		RETURN_IF_FALSE(t.Assert(writeRun(secondFile, nested) && standalone.Construct</*BufferSize=*/1024>(singleFile)
				&& standalone.GetBranchViews().size() == 6,
			true, "Read sibling routes and nested repetitions"));
		const auto& sibling{ standalone.GetBranchViews().at(1061194).GetAnalytics() };
		RETURN_IF_FALSE(t.Assert(sibling.GetRepeats().size() == 2 && sibling.GetSampleCount() == 15
				&& std::ranges::all_of(sibling.GetRepeats() | std::views::values,
					[](const auto& repeat) { return repeat.GetDurations().GetSampleCount() == 1; }),
			true, "A later route cannot inherit the copy count of a completed sibling"));
		const auto& inner{ standalone.GetBranchViews().at(1061195).GetAnalytics() };
		RETURN_IF_FALSE(t.Assert(inner.GetRepeats().size() == 2 && inner.GetSampleCount() == 11
				&& std::ranges::any_of(inner.GetRepeats() | std::views::values,
					[](const auto& repeat) {
						return repeat.GetDurations().GetSampleCount() == 2
							&& repeat.GetDurations().GetPercentiles().front() == 3;
					}),
			true, "Every outer copy contributes its own inner span without duplicating gaps"));
		const auto& blocks{ standalone.GetAnalytics().GetRepeats() };
		RETURN_IF_FALSE(t.Assert(blocks.contains("A(1) -> C(1) -> D(1) -> E(1) ~> A(1)")
				&& blocks.contains("A(1) -> B(1) -> D(1) -> E(1) ~> A(1)"),
			true, "Repeated blocks with the same endpoints and different interiors retain independent timings"));
		const auto lengths{ blocks.find("S(1) -> B(1) -> B(1)") };
		const auto& edges{ standalone.GetAnalytics().GetRows() };
		RETURN_IF_FALSE(t.Assert(lengths != blocks.end() && lengths->second.GetRepetitions().contains(5)
				&& lengths->second.GetRepetitions().contains(11)
				&& lengths->second.GetDurations().GetPercentiles().front() == 7
				&& edges.at(lengths->first).GetSampleCount() == 14
				&& edges.at("S(1) -> B(1) -> T(1)").GetSampleCount() == 2,
			true, "A long run retains its incoming context and shares the exit with a shorter run"));
		SString<512> emptyPath;
		RETURN_IF_FALSE(t.Assert(!analyzer.Construct</*BufferSize=*/1024>(emptyPath) && !analyzer.IsConstructed()
				&& analyzer.GetTrees().empty() && analyzer.GetAnalytics().GetSampleCount() == 0
				&& analyzer.GetAnalytics().GetRows().empty() && analyzer.GetPatterns().GetGapCount() == 0
				&& !analyzer.Print(report),
			true, "A failed reload leaves no cached analysis"));
	}

	return t.Passed<bool>();
}

} // namespace Unit

} // namespace Test

} // namespace MSAPI

#endif // MSAPI_UNIT_TEST_LOG_ANALYZER_INL
