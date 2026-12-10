            package com.willie.mancala;

            import android.os.Bundle;
            import android.view.KeyEvent;
            import android.widget.EditText;
            import android.widget.TextView;
            import com.willie.mancala.MainActivity;
            import e.j;
            import java.util.ArrayList;
            
            /* JADX INFO: compiled from: r8-map-id-b8c8160b7f2f65214d84fe70144bd99b46f3b306f8b7c888fc47139bef1e68ed */
            /* JADX INFO: loaded from: classes.dex */
            public class MainActivity extends j {
                public static final /* synthetic */ int G = 0;
                public int A;
                public byte B = 0;
                public byte C = 0;
                public byte D = 0;
                public byte E = 0;
                public ArrayList F;

                /* JADX INFO: renamed from: v, reason: collision with root package name */
                public TextView f1107v;

                /* JADX INFO: renamed from: w, reason: collision with root package name */
                public EditText f1108w;

                /* JADX INFO: renamed from: x, reason: collision with root package name */
                public int f1109x;

                /* JADX INFO: renamed from: y, reason: collision with root package name */
                public int f1110y;

                /* JADX INFO: renamed from: z, reason: collision with root package name */
                public int f1111z;

                @Override // e.j, androidx.activity.n, y.f, android.app.Activity
                public final void onCreate(Bundle bundle) {
/* 1 */             super.onCreate(bundle);
/* 7 */             setContentView(R.layout.activity_main);
/* 19 */            this.f1107v = (TextView) findViewById(R.id.outputText);
/* 30 */            this.f1108w = (EditText) findViewById(R.id.inputText);
/* 34 */            s("Type 'rule' to view the rules, 'info' to view the information, or 'exit' to quit and optionally start another game anytime.\n\n");
/* 39 */            s("Enter the number of pits each player has: ");
/* 49 */            this.f1108w.setOnEditorActionListener(new TextView.OnEditorActionListener() { // from class: g2.a
                        @Override // android.widget.TextView.OnEditorActionListener
                        public final boolean onEditorAction(TextView textView, int i3, KeyEvent keyEvent) {
/* 3 */                     if (i3 != 6) {
/* 5 */                         int i4 = MainActivity.G;
/* 7 */                         if (keyEvent == null || keyEvent.getKeyCode() != 66) {
/* 2 */                             return false;
                                }
                            }
/* 19 */                    MainActivity mainActivity = this.f1641a;
/* 35 */                    String strReplaceAll = mainActivity.f1108w.getText().toString().replaceAll("\\s+$", "");
/* 50 */                    if (strReplaceAll == "") {
/* 52 */                        mainActivity.s("\n");
                            } else {
/* 57 */                        byte b = mainActivity.B;
/* 65 */                        if (b == -1) {
/* 75 */                            if (strReplaceAll.substring(0, 1).equalsIgnoreCase("y")) {
/* 79 */                                mainActivity.s("Exiting the game...\n");
/* 82 */                                mainActivity.s("\nDo you want to start another game? (y/n): ");
/* 85 */                                mainActivity.B = (byte) 3;
                                    } else {
/* 91 */                                mainActivity.s("Cancelled.\n");
/* 96 */                                mainActivity.B = mainActivity.C;
/* 98 */                                mainActivity.z();
                                    }
                                } else if (b == 0) {
/* 120 */                           mainActivity.s("\n" + strReplaceAll + "\n");
/* 127 */                           if (!mainActivity.x(strReplaceAll)) {
                                        try {
/* 131 */                                   int i5 = Integer.parseInt(strReplaceAll);
/* 135 */                                   mainActivity.f1109x = i5;
/* 137 */                                   if (i5 > 0) {
/* 139 */                                       mainActivity.B = (byte) 1;
/* 143 */                                       mainActivity.s("Enter the number of seeds per pit: ");
                                            } else {
/* 148 */                                       mainActivity.s("Invalid input. Please enter a positive integer.\n");
                                            }
                                        } catch (NumberFormatException unused) {
/* 153 */                                   mainActivity.s("Invalid input. Please enter a positive integer.\n");
                                        }
                                    }
                                } else if (b == 1) {
/* 176 */                           mainActivity.s("\n" + strReplaceAll + "\n");
/* 183 */                           if (!mainActivity.x(strReplaceAll)) {
                                        try {
/* 189 */                                   int i6 = Integer.parseInt(strReplaceAll);
/* 193 */                                   mainActivity.f1110y = i6;
/* 195 */                                   if (i6 <= 0 || i6 * mainActivity.f1109x > 999) {
/* 229 */                                       mainActivity.s("Invalid input. Please enter a positive integer between 1 and " + (999 / mainActivity.f1109x) + ".\n");
                                            } else {
/* 203 */                                       mainActivity.B = (byte) 2;
/* 205 */                                       mainActivity.w();
                                            }
                                        } catch (NumberFormatException unused2) {
/* 252 */                                   mainActivity.s("Invalid input. Please enter a positive integer between 1 and " + (999 / mainActivity.f1109x) + ".\n");
                                        }
                                    }
                                } else if (b == 2) {
/* 274 */                           mainActivity.s("\n" + strReplaceAll + "\n");
/* 281 */                           if (!mainActivity.x(strReplaceAll)) {
                                        try {
/* 289 */                                   int i7 = Integer.parseInt(strReplaceAll) - 1;
/* 290 */                                   mainActivity.A = i7;
/* 292 */                                   if (i7 < 0 || i7 >= mainActivity.f1109x) {
/* 372 */                                       mainActivity.s("Invalid pit number. Try again.\n");
                                            } else {
/* 299 */                                       byte bV = mainActivity.v();
/* 307 */                                       mainActivity.D = mainActivity.t();
/* 309 */                                       mainActivity.y();
/* 314 */                                       if (mainActivity.D == 1) {
/* 316 */                                           mainActivity.u();
/* 321 */                                           mainActivity.s("Do you want to start another game? (y/n): ");
/* 324 */                                           mainActivity.B = (byte) 3;
                                                } else {
/* 327 */                                           if (bV == 0) {
/* 334 */                                               mainActivity.E = (byte) ((mainActivity.E + 1) % 2);
                                                    }
/* 366 */                                           mainActivity.s("Player " + (mainActivity.E + 1) + ", choose a pit (1-" + mainActivity.f1109x + ") : ");
                                                }
                                            }
                                        } catch (NumberFormatException unused3) {
/* 378 */                                   mainActivity.s("Invalid input. Please enter a pit number, 'exit', or 'rule'.\n");
                                        }
                                    }
                                } else if (b == 3) {
/* 399 */                           mainActivity.s(strReplaceAll + "\n");
/* 406 */                           if (strReplaceAll.equalsIgnoreCase("y")) {
/* 410 */                               mainActivity.s("\nNew game started:\n");
/* 415 */                               mainActivity.s("Enter the number of pits each player has: ");
/* 418 */                               mainActivity.B = (byte) 0;
                                    } else if (strReplaceAll.equalsIgnoreCase("n")) {
/* 429 */                               mainActivity.finish();
                                    } else {
/* 433 */                               mainActivity.s("\nDo you want to start another game? (y/n): ");
                                    }
                                }
                            }
/* 438 */                   mainActivity.f1108w.setText("");
/* 47 */                    return true;
                        }
                    });
                }

                public final void s(String str) {
/* 3 */             this.f1107v.append(str);
                }

                public final byte t() {
                    int i3;
/* 1 */             int i4 = 0;
/* 6 */             int i5 = 0;
/* 7 */             int iIntValue = 0;
/* 8 */             int iIntValue2 = 0;
                    while (true) {
/* 9 */                 i3 = this.f1109x;
/* 12 */                if (i5 >= i3) {
                            break;
                        }
/* 26 */                iIntValue2 += ((Integer) this.F.get(i5)).intValue();
/* 43 */                iIntValue += ((Integer) this.F.get(this.f1109x + 1 + i5)).intValue();
/* 44 */                i5++;
                    }
/* 47 */            if (iIntValue == 0) {
                        while (true) {
/* 49 */                    int i6 = this.f1109x;
/* 51 */                    if (i4 >= i6) {
                                break;
                            }
/* 53 */                    ArrayList arrayList = this.F;
/* 82 */                    arrayList.set(i6, Integer.valueOf(((Integer) this.F.get(i4)).intValue() + ((Integer) arrayList.get(i6)).intValue()));
/* 87 */                    this.F.set(i4, 0);
/* 90 */                    i4++;
                        }
                    } else {
/* 93 */                if (iIntValue2 != 0) {
/* 1 */                     return (byte) 0;
                        }
/* 95 */                int i7 = i3 + 1;
                        while (true) {
/* 98 */                    int i8 = this.f1111z - 1;
/* 99 */                    if (i7 >= i8) {
                                break;
                            }
/* 101 */                   ArrayList arrayList2 = this.F;
/* 130 */                   arrayList2.set(i8, Integer.valueOf(((Integer) this.F.get(i7)).intValue() + ((Integer) arrayList2.get(i8)).intValue()));
/* 135 */                   this.F.set(i7, 0);
/* 138 */                   i7++;
                        }
                    }
/* 11 */            return (byte) 1;
                }

                public final void u() {
/* 11 */            int iIntValue = ((Integer) this.F.get(this.f1109x)).intValue();
/* 27 */            int iIntValue2 = ((Integer) this.F.get(this.f1111z - 1)).intValue();
/* 33 */            if (iIntValue > iIntValue2) {
/* 52 */                s("Player 1 wins with " + iIntValue + " seeds!\n\n");
/* 55 */                return;
                    }
/* 56 */            if (iIntValue2 <= iIntValue) {
/* 81 */                s("It's a tie!\n\n");
/* 106 */               return;
                    }
/* 75 */            s("Player 2 wins with " + iIntValue2 + " seeds!\n\n");
                }

                public final byte v() {
/* 1 */             int i3 = 0;
/* 18 */            int i4 = (this.E == 0 ? 0 : this.f1109x + 1) + this.A;
/* 27 */            int iIntValue = ((Integer) this.F.get(i4)).intValue();
/* 31 */            if (iIntValue == 0) {
/* 8 */                 return (byte) 1;
                    }
/* 36 */            this.F.set(i4, 0);
/* 39 */            while (iIntValue > 0) {
/* 43 */                int i5 = this.f1111z;
/* 45 */                i4 = (i4 + 1) % i5;
/* 55 */                if (i4 != (this.E == 0 ? i5 - 1 : this.f1109x)) {
/* 58 */                    ArrayList arrayList = this.F;
/* 75 */                    arrayList.set(i4, Integer.valueOf(((Integer) arrayList.get(i4)).intValue() + 1));
/* 78 */                    iIntValue--;
                        }
                    }
/* 81 */            int i6 = this.f1109x;
/* 83 */            if (i4 != i6 && i4 != this.f1111z - 1 && this.E == i4 / (i6 + 1) && ((Integer) this.F.get(i4)).intValue() == 1) {
/* 115 */               int i7 = (this.f1111z - 2) - i4;
/* 128 */               if (((Integer) this.F.get(i7)).intValue() > 0) {
/* 130 */                   ArrayList arrayList2 = this.F;
/* 132 */                   byte b = this.E;
/* 178 */                   arrayList2.set(b == 0 ? this.f1109x : this.f1111z - 1, Integer.valueOf(((Integer) this.F.get(i7)).intValue() + ((Integer) arrayList2.get(b == 0 ? this.f1109x : this.f1111z - 1)).intValue() + 1));
/* 183 */                   this.F.set(i7, 0);
/* 188 */                   this.F.set(i4, 0);
                        }
                    }
/* 191 */           byte b3 = this.E;
/* 193 */           if ((b3 == 0 && i4 == this.f1109x) || (b3 == 1 && i4 == this.f1111z - 1)) {
/* 206 */               i3 = 1;
                    }
/* 207 */           return (byte) i3;
                }

                public final void w() {
/* 7 */             this.f1111z = (this.f1109x * 2) + 2;
/* 16 */            this.F = new ArrayList(this.f1111z);
/* 25 */            for (int i3 = 0; i3 < this.f1111z; i3++) {
/* 35 */                this.F.add(Integer.valueOf(this.f1110y));
                    }
/* 45 */            this.F.set(this.f1109x, 0);
/* 54 */            this.F.set(this.f1111z - 1, 0);
/* 59 */            s("\nGame setup:\n");
/* 64 */            s("  - Player 1's pits start on the left side of the board.\n");
/* 69 */            s("  - Player 2's pits start on the right side of the board.\n");
/* 74 */            s("  - Player 1's store is at the right end of the board.\n");
/* 79 */            s("  - Player 2's store is at the left end of the board.\n");
/* 84 */            s("  - The pits and stores are arranged in a line, with Player 1's pits followed by Player 1's store, then Player 2's pits and Player 2's store.\n");
/* 118 */           s("  - Each player has " + this.f1109x + " pits and " + this.f1110y + " seeds in each pit initially.\n");
/* 123 */           s("Type 'rule' to view the rules, 'info' to view the information, or 'exit' to quit and optionally start another game anytime.\n\n");
/* 126 */           y();
/* 162 */           s("Player " + (this.E + 1) + ", choose a pit (1-" + this.f1109x + ") : ");
                }

                public final boolean x(String str) {
/* 8 */             if (str.equals("exit")) {
/* 12 */                s("Are you sure you want to quit? (y/n): ");
/* 17 */                this.C = this.B;
/* 20 */                this.B = (byte) -1;
/* 7 */                 return true;
                    }
/* 29 */            if (!str.equals("rule")) {
/* 126 */               if (!str.equals("info")) {
/* 137 */                   return false;
                        }
/* 130 */               s("\nThis is Mancala made by `https://github.com/Willie169`.\n\n");
/* 133 */               z();
/* 7 */                 return true;
                    }
/* 33 */            s("\nMancala Rules:\n");
/* 38 */            s("1. The board has two rows of pits, one for each player. Each player has a row of pits and a store.\n");
/* 43 */            s("2. Each player has a certain number of pits (defined at the beginning of the game) and each pit starts with the same number of seeds (also defined at the beginning).\n");
/* 48 */            s("3. The board setup is as follows:\n");
/* 53 */            s("  - Player 1's pits start on the left side of the board.\n");
/* 58 */            s("  - Player 2's pits start on the right side of the board.\n");
/* 63 */            s("  - Player 1's store is at the right end of the board.\n");
/* 68 */            s("  - Player 2's store is at the left end of the board.\n");
/* 73 */            s("  - The pits and stores are arranged in a line, with Player 1's pits followed by Player 1's store, then Player 2's pits and Player 2's store.\n");
/* 78 */            s("4. Players take turns selecting one of their pits to move the seeds. The seeds are distributed counter-clockwise around the board.\n");
/* 83 */            s("5. Seeds are placed one by one in each subsequent pit, including the player's store but excluding the opponent's store.\n");
/* 88 */            s("6. If the last seed lands in the player's store, they get another turn.\n");
/* 93 */            s("7. If the last seed lands in an empty pit on the player's side, they capture all seeds in the opposite pit (if it contains seeds) and add them to their store.\n");
/* 98 */            s("8. The game ends when all pits on one side are empty. The remaining seeds are moved to the respective stores.\n");
/* 103 */           s("9. The player with the most seeds in their store at the end of the game wins.\n");
/* 108 */           s("10. If both players have the same number of seeds in their stores, the game is a tie.\n");
/* 113 */           s("Type 'rule' to view the rules, 'info' to view the information, or 'exit' to quit and optionally start another game anytime.\n\n");
/* 116 */           z();
/* 7 */             return true;
                }

                public final void y() {
/* 3 */             s("\nPlayer 2\n");
/* 8 */             s(" ");
/* 17 */            for (int i3 = this.f1111z - 2; i3 > this.f1109x; i3 += -1) {
/* 40 */                s(" " + this.F.get(i3) + " ");
                    }
/* 70 */            s("\n " + this.F.get(this.f1111z - 1));
/* 79 */            for (int i4 = 0; i4 < this.f1109x + 1; i4++) {
/* 83 */                s("  ");
                    }
/* 114 */           s("   " + this.F.get(this.f1109x) + "\n ");
/* 119 */           for (int i5 = 0; i5 < this.f1109x; i5++) {
/* 142 */               s(" " + this.F.get(i5) + " ");
                    }
/* 150 */           s("\nPlayer 1\n\n");
                }

                public final void z() {
/* 1 */             byte b = this.B;
/* 3 */             if (b == 0) {
/* 7 */                 s("Enter the number of pits each player has: ");
/* 10 */                return;
                    }
/* 12 */            if (b == 1) {
/* 16 */                s("Enter the number of seeds per pit: ");
/* 19 */                return;
                    }
/* 21 */            if (b == 2) {
/* 23 */                y();
/* 58 */                s("Player " + (this.E + 1) + ", choose a pit (1-" + this.f1109x + ") : ");
                    }
                }
            }
