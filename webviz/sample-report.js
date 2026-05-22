window.__WEBVIZ_SAMPLE_REPORT__ = {
    "generatedAt":  "2026-04-23T12:22:18",
    "project":  "mycpu-la",
    "mode":  "static",
    "stage":  "ready",
    "sourceFolder":  "C:/Users/DELL/Desktop/CA/mycpu-la/tests/tmp",
    "gates":  {
                  "gdb_stub":  "PASS",
                  "terminal_game_demo":  "PASS",
                  "run_all":  "PASS",
                  "demo_full":  "PASS",
                  "delivery_gate":  "PASS",
                  "webviz_export":  "PASS"
              },
    "metrics":  {
                    "program_output":  "PASS",
                    "pipeline_output":  "PASS",
                    "run_all":  "PASS",
                    "demo_full":  "PASS",
                    "delivery_gate":  "PASS",
                    "webviz_export":  "PASS",
                    "gdb":  "PASS",
                    "terminal_game":  "PASS"
                },
    "timeline":  [
                     {
                         "time":  "10:02:57",
                         "step":  "server",
                         "status":  "PASS",
                         "detail":  "static server started on http://127.0.0.1:8123/"
                     },
                     {
                         "time":  "10:02:57",
                         "step":  "gdb-stub",
                         "status":  "RUNNING",
                         "detail":  "starting smoke on port 9016"
                     },
                     {
                         "time":  "10:02:58",
                         "step":  "gdb-stub",
                         "status":  "PASS",
                         "detail":  "register and memory write/read smoke completed"
                     },
                     {
                         "time":  "10:02:58",
                         "step":  "program-output",
                         "status":  "RUNNING",
                         "detail":  "running built-in demo output smoke"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "program-output",
                         "status":  "PASS",
                         "detail":  "built-in demo output smoke completed"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "pipeline-output",
                         "status":  "RUNNING",
                         "detail":  "generating pipeline trace preview"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "pipeline-output",
                         "status":  "PASS",
                         "detail":  "pipeline trace preview generated"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "terminal-game",
                         "status":  "RUNNING",
                         "detail":  "running scripted long-path snake demo"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "terminal-game",
                         "status":  "PASS",
                         "detail":  "scripted terminal demo ate all beans and grew the snake"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "webviz-export",
                         "status":  "RUNNING",
                         "detail":  "refreshing report JSON"
                     },
                     {
                         "time":  "10:02:59",
                         "step":  "webviz-export",
                         "status":  "PASS",
                         "detail":  "webviz sample report refreshed"
                     }
                 ],
    "summary":  {
                    "gateTotal":  6,
                    "gatePass":  6,
                    "gateFail":  0,
                    "gateUnknown":  0,
                    "completion":  100,
                    "eventCount":  11,
                    "lastStep":  "webviz-export",
                    "lastStatus":  "PASS",
                    "lastDetail":  "webviz sample report refreshed"
                },
    "evidenceFiles":  [
                          "./tests/tmp/demo_full.log",
                          "./tests/tmp/delivery_gate_summary.txt",
                          "./tests/tmp/terminal_game_demo.log",
                          "./tests/tmp/pipeline_preview.kv",
                          "./tests/tmp/qemu_prepared.kv",
                          "./tests/tmp/live-demo.json"
                      ],
    "artifacts":  {
                      "programOutput":  {
                                            "title":  "Program Output",
                                            "kind":  "log",
                                            "lineCount":  11,
                                            "lines":  [
                                                          "[INFO] ========== stats ==========",
                                                          "instructions: 4",
                                                          "cycles:       8",
                                                          "cpi:          2.000",
                                                          "branch acc:   0.000%",
                                                          "icache hit:   85.714%",
                                                          "[INFO] [demo] pipeline_arithmetic: PASS",
                                                          "OK",
                                                          "[INFO] [demo] uart_mmio_output: PASS",
                                                          "[INFO] [demo] exception_ale_trap: PASS",
                                                          "[INFO] [demo] difftest_roundtrip: PASS"
                                                      ],
                                            "text":  "[INFO] ========== stats ==========\ninstructions: 4\ncycles:       8\ncpi:          2.000\nbranch acc:   0.000%\nicache hit:   85.714%\n[INFO] [demo] pipeline_arithmetic: PASS\nOK\n[INFO] [demo] uart_mmio_output: PASS\n[INFO] [demo] exception_ale_trap: PASS\n[INFO] [demo] difftest_roundtrip: PASS"
                                        },
                      "pipelineOutput":  {
                                             "title":  "CPU Pipeline Output",
                                             "kind":  "trace",
                                             "lineCount":  4,
                                             "lines":  [
                                                           "pc=0x1d000000 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x1 r5=0x0 r6=0x200 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0",
                                                           "pc=0x1d000004 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x200 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0",
                                                           "pc=0x1d000008 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x0 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0",
                                                           "pc=0x1d00000c r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x0 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x0 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0"
                                                       ],
                                             "text":  "pc=0x1d000000 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x1 r5=0x0 r6=0x200 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0\npc=0x1d000004 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x200 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0\npc=0x1d000008 r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x0 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x1d000000 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0\npc=0x1d00000c r0=0x0 r1=0x0 r2=0x0 r3=0x0 r4=0x0 r5=0x0 r6=0x0 r7=0x0 r8=0x0 r9=0x0 r10=0x0 r11=0x0 r12=0x0 r13=0x1c0000a8 r14=0x0 r15=0x0 r16=0x0 r17=0x0 r18=0x0 r19=0x0 r20=0x0 r21=0x0 r22=0x0 r23=0x0 r24=0x0 r25=0x0 r26=0x0 r27=0x0 r28=0x0 r29=0x0 r30=0x0 r31=0x0 crmd=0x8 prmd=0x0 ecfg=0x0 estat=0x0 era=0x0 eentry=0x0 pgdl=0x0 tcfg=0x0"
                                         },
                      "gameScreen":  {
                                         "title":  "Game Screen",
                                         "kind":  "screen",
                                         "lineCount":  11,
                                         "lines":  [
                                                       "######################",
                                                       "#....................#",
                                                       "#....................#",
                                                       "#....................#",
                                                       "#....................#",
                                                       "#.............@......#",
                                                       "#.......ooooo.o......#",
                                                       "#.......o.....o......#",
                                                       "#.......ooooooo......#",
                                                       "#....................#",
                                                       "######################"
                                                   ],
                                         "text":  "######################\n#....................#\n#....................#\n#....................#\n#....................#\n#.............@......#\n#.......ooooo.o......#\n#.......o.....o......#\n#.......ooooooo......#\n#....................#\n######################",
                                         "frameCount":  99,
                                         "frames":  [
                                                        {
                                                            "step":  0,
                                                            "label":  "[terminal-game] step=0 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#@................*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  1,
                                                            "label":  "[terminal-game] step=1 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.@...............*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  2,
                                                            "label":  "[terminal-game] step=2 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#..@..............*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  3,
                                                            "label":  "[terminal-game] step=3 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#...@.............*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  4,
                                                            "label":  "[terminal-game] step=4 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....@............*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  5,
                                                            "label":  "[terminal-game] step=5 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.....@...........*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  6,
                                                            "label":  "[terminal-game] step=6 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#......@..........*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  7,
                                                            "label":  "[terminal-game] step=7 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.......@.........*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  8,
                                                            "label":  "[terminal-game] step=8 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#........@........*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  9,
                                                            "label":  "[terminal-game] step=9 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.........@.......*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  10,
                                                            "label":  "[terminal-game] step=10 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#..........@......*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  11,
                                                            "label":  "[terminal-game] step=11 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#...........@.....*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  12,
                                                            "label":  "[terminal-game] step=12 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#............@....*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  13,
                                                            "label":  "[terminal-game] step=13 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.............@...*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  14,
                                                            "label":  "[terminal-game] step=14 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#..............@..*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  15,
                                                            "label":  "[terminal-game] step=15 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#...............@.*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  16,
                                                            "label":  "[terminal-game] step=16 (scripted) length=1 food_left=15",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#................@*..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  17,
                                                            "label":  "[terminal-game] step=17 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#................@o..#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  18,
                                                            "label":  "[terminal-game] step=18 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#.................@..#",
                                                                          "#.................o..#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  19,
                                                            "label":  "[terminal-game] step=19 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#.................@..#",
                                                                          "#..*............*.o..#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  20,
                                                            "label":  "[terminal-game] step=20 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*.@..#",
                                                                          "#.................o..#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  21,
                                                            "label":  "[terminal-game] step=21 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#.................@..#",
                                                                          "#....*........*...o..#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  22,
                                                            "label":  "[terminal-game] step=22 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*...@..#",
                                                                          "#.......*...*.....o..#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  23,
                                                            "label":  "[terminal-game] step=23 (scripted) length=2 food_left=14",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*.....@..#",
                                                                          "#....*..........*.o..#",
                                                                          "#..*....*.*.*.*...*..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  24,
                                                            "label":  "[terminal-game] step=24 (scripted) length=3 food_left=13",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*.....@..#",
                                                                          "#....*..........*.o..#",
                                                                          "#..*....*.*.*.*...o..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  25,
                                                            "label":  "[terminal-game] step=25 (scripted) length=3 food_left=13",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*.@..#",
                                                                          "#..*....*.*.*.*..oo..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  26,
                                                            "label":  "[terminal-game] step=26 (scripted) length=3 food_left=13",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*.oo@..#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  27,
                                                            "label":  "[terminal-game] step=27 (scripted) length=3 food_left=13",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.*oo@...#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  28,
                                                            "label":  "[terminal-game] step=28 (scripted) length=4 food_left=12",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*.ooo@...#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  29,
                                                            "label":  "[terminal-game] step=29 (scripted) length=4 food_left=12",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.*ooo@....#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  30,
                                                            "label":  "[terminal-game] step=30 (scripted) length=5 food_left=11",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*.oooo@....#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  31,
                                                            "label":  "[terminal-game] step=31 (scripted) length=5 food_left=11",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.*oooo@.....#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  32,
                                                            "label":  "[terminal-game] step=32 (scripted) length=6 food_left=10",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*.ooooo@.....#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  33,
                                                            "label":  "[terminal-game] step=33 (scripted) length=6 food_left=10",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....*ooooo@......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  34,
                                                            "label":  "[terminal-game] step=34 (scripted) length=7 food_left=9",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*....oooooo@......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  35,
                                                            "label":  "[terminal-game] step=35 (scripted) length=7 food_left=9",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*...oooooo@.......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  36,
                                                            "label":  "[terminal-game] step=36 (scripted) length=7 food_left=9",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*..oooooo@........#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  37,
                                                            "label":  "[terminal-game] step=37 (scripted) length=7 food_left=9",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*.oooooo@.........#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  38,
                                                            "label":  "[terminal-game] step=38 (scripted) length=7 food_left=9",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..*oooooo@..........#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  39,
                                                            "label":  "[terminal-game] step=39 (scripted) length=8 food_left=8",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#..ooooooo@..........#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  40,
                                                            "label":  "[terminal-game] step=40 (scripted) length=8 food_left=8",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..oooooo@...........#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  41,
                                                            "label":  "[terminal-game] step=41 (scripted) length=8 food_left=8",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..ooooo@............#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  42,
                                                            "label":  "[terminal-game] step=42 (scripted) length=8 food_left=8",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#....................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..oooo@.............#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  43,
                                                            "label":  "[terminal-game] step=43 (scripted) length=8 food_left=8",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..*............*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..ooo@..............#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  44,
                                                            "label":  "[terminal-game] step=44 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..o............*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..ooo@..............#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  45,
                                                            "label":  "[terminal-game] step=45 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..oo...........*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..oo@...............#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  46,
                                                            "label":  "[terminal-game] step=46 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..ooo..........*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..o@................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  47,
                                                            "label":  "[terminal-game] step=47 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..oooo.........*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..o.*..........*....#",
                                                                          "#..@.................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  48,
                                                            "label":  "[terminal-game] step=48 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..ooooo........*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..o....*...*........#",
                                                                          "#..@.*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  49,
                                                            "label":  "[terminal-game] step=49 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..oooooo.......*....#",
                                                                          "#..o.................#",
                                                                          "#..o.*........*......#",
                                                                          "#..@....*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  50,
                                                            "label":  "[terminal-game] step=50 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..ooooooo......*....#",
                                                                          "#..o.................#",
                                                                          "#..@.*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  51,
                                                            "label":  "[terminal-game] step=51 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..oooooooo.....*....#",
                                                                          "#..@.................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  52,
                                                            "label":  "[terminal-game] step=52 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..@oooooooo....*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  53,
                                                            "label":  "[terminal-game] step=53 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#...@oooooooo...*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  54,
                                                            "label":  "[terminal-game] step=54 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....@oooooooo..*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  55,
                                                            "label":  "[terminal-game] step=55 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.....@oooooooo.*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  56,
                                                            "label":  "[terminal-game] step=56 (scripted) length=9 food_left=7",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#......@oooooooo*....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  57,
                                                            "label":  "[terminal-game] step=57 (scripted) length=10 food_left=6",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#......@ooooooooo....#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  58,
                                                            "label":  "[terminal-game] step=58 (scripted) length=10 food_left=6",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.......@oooooooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  59,
                                                            "label":  "[terminal-game] step=59 (scripted) length=10 food_left=6",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#........@ooooooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*........#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  60,
                                                            "label":  "[terminal-game] step=60 (scripted) length=10 food_left=6",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.........@oooooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*..........*....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  61,
                                                            "label":  "[terminal-game] step=61 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.........@oooooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*..........o....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  62,
                                                            "label":  "[terminal-game] step=62 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..........@ooooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*.........oo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  63,
                                                            "label":  "[terminal-game] step=63 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#...........@oooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*........ooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  64,
                                                            "label":  "[terminal-game] step=64 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#............@ooo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*.......oooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  65,
                                                            "label":  "[terminal-game] step=65 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.............@oo....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*......ooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  66,
                                                            "label":  "[terminal-game] step=66 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..............@o....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*.....oooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  67,
                                                            "label":  "[terminal-game] step=67 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#...............@....#",
                                                                          "#...............o....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*....ooooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  68,
                                                            "label":  "[terminal-game] step=68 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#...............@....#",
                                                                          "#....*........*.o....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*...oooooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  69,
                                                            "label":  "[terminal-game] step=69 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....*........*.@....#",
                                                                          "#.......*...*...o....#",
                                                                          "#....*..ooooooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  70,
                                                            "label":  "[terminal-game] step=70 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*...@....#",
                                                                          "#....*.oooooooooo....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  71,
                                                            "label":  "[terminal-game] step=71 (scripted) length=11 food_left=5",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....*oooooooooo@....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  72,
                                                            "label":  "[terminal-game] step=72 (scripted) length=12 food_left=4",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#.......*...*........#",
                                                                          "#....ooooooooooo@....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  73,
                                                            "label":  "[terminal-game] step=73 (scripted) length=12 food_left=4",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....*........*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oooooooooo@.....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  74,
                                                            "label":  "[terminal-game] step=74 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....o........*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oooooooooo@.....#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  75,
                                                            "label":  "[terminal-game] step=75 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oo.......*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....ooooooooo@......#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  76,
                                                            "label":  "[terminal-game] step=76 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....ooo......*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oooooooo@.......#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  77,
                                                            "label":  "[terminal-game] step=77 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooo.....*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....ooooooo@........#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  78,
                                                            "label":  "[terminal-game] step=78 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....ooooo....*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oooooo@.........#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  79,
                                                            "label":  "[terminal-game] step=79 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooo...*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....ooooo@..........#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  80,
                                                            "label":  "[terminal-game] step=80 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....ooooooo..*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oooo@...........#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  81,
                                                            "label":  "[terminal-game] step=81 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooooo.*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....ooo@............#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  82,
                                                            "label":  "[terminal-game] step=82 (scripted) length=13 food_left=3",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....ooooooooo*......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oo@.............#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  83,
                                                            "label":  "[terminal-game] step=83 (scripted) length=14 food_left=2",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooooooo......#",
                                                                          "#....o..*...*........#",
                                                                          "#....oo@.............#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  84,
                                                            "label":  "[terminal-game] step=84 (scripted) length=14 food_left=2",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooooooo......#",
                                                                          "#....o..*...*.o......#",
                                                                          "#....o@..............#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  85,
                                                            "label":  "[terminal-game] step=85 (scripted) length=14 food_left=2",
                                                            "command":  "s",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooooooo......#",
                                                                          "#....o..*...*.o......#",
                                                                          "#....@........o......#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  86,
                                                            "label":  "[terminal-game] step=86 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....oooooooooo......#",
                                                                          "#....@..*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#.............o......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  87,
                                                            "label":  "[terminal-game] step=87 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....@ooooooooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#............oo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  88,
                                                            "label":  "[terminal-game] step=88 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.....@oooooooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#...........ooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  89,
                                                            "label":  "[terminal-game] step=89 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#......@ooooooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#..........oooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  90,
                                                            "label":  "[terminal-game] step=90 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.......@oooooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#.........ooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  91,
                                                            "label":  "[terminal-game] step=91 (scripted) length=14 food_left=2",
                                                            "command":  "a",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#........@ooooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#........oooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  92,
                                                            "label":  "[terminal-game] step=92 (scripted) length=14 food_left=2",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.........@oooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.............o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  93,
                                                            "label":  "[terminal-game] step=93 (scripted) length=14 food_left=2",
                                                            "command":  "w",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..........@ooo......#",
                                                                          "#.......*...*.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  94,
                                                            "label":  "[terminal-game] step=94 (scripted) length=15 food_left=1",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#..........@ooo......#",
                                                                          "#.......o...*.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  95,
                                                            "label":  "[terminal-game] step=95 (scripted) length=15 food_left=1",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#...........@oo......#",
                                                                          "#.......oo..*.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  96,
                                                            "label":  "[terminal-game] step=96 (scripted) length=15 food_left=1",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#............@o......#",
                                                                          "#.......ooo.*.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  97,
                                                            "label":  "[terminal-game] step=97 (scripted) length=15 food_left=1",
                                                            "command":  "d",
                                                            "result":  null,
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.............@......#",
                                                                          "#.......oooo*.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        },
                                                        {
                                                            "step":  98,
                                                            "label":  "[terminal-game] step=98 (scripted) length=16 food_left=0",
                                                            "command":  "",
                                                            "result":  "[INFO] terminal game result: PASS",
                                                            "lines":  [
                                                                          "######################",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#....................#",
                                                                          "#.............@......#",
                                                                          "#.......ooooo.o......#",
                                                                          "#.......o.....o......#",
                                                                          "#.......ooooooo......#",
                                                                          "#....................#",
                                                                          "######################"
                                                                      ]
                                                        }
                                                    ]
                                     }
                  }
};
