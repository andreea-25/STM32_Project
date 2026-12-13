# Real-time banking system (STM32 + FreeRTOS)

Project for the Real-Time Systems course: a bank with 3 accounts (A, B, C), each starting with 1000 lei, and 2 ATMs that move money between accounts. The total of 3000 lei must never change, and an auditor checks this periodically.

Each ATM has its own keypad and its own row on the LCD. The user picks a source account, enters the PIN and a maximum amount, and the ATM then makes random transfers from that account to the other two until the chosen amount is used up.

## Hardware

- Board: **NUCLEO-F401RE**
- 16x2 LCD with I2C module (PCF8574, address 0x27)
- 2 × 4x4 matrix keypads (S1–S16)
- 3 LEDs for the accounts, on-board LD2 LED for the audit
- 1 push button for stress mode

| Component | Pins |
|---|---|
| LCD (I2C1) | SCL = PB8 (D15), SDA = PB9 (D14) |
| Account LED A / B / C | PA9 (D8) / PA8 (D7) / PB5 (D4) |
| Audit LED | PA5 (LD2, on board) |
| Keypad 1: rows / columns | PC0–PC3 / PC4–PC7 |
| Keypad 2: rows / columns | PB12–PB15 / PC8–PC11 |
| Stress button | PA10 (D2), wired to 3V3, pull-down |
| UART (PC terminal) | USART2, PA2 / PA3, through ST-LINK |

Keypad rows are configured as Open Drain outputs, and columns as inputs with pull-up.

## Tasks and priorities

| Task | Priority | Role |
|---|---|---|
| Audit | High | Periodically checks that the accounts add up to 3000 |
| Bancomat1, Bancomat2 | Normal | User dialog and transfers |
| Operator | BelowNormal | UART commands and the stress button |

## RTOS objects

| Object | Role |
|---|---|
| `mutexContA`, `mutexContB`, `mutexContC` | Protect the balance of each account |
| `mutexUart` | Keeps lines sent over UART from mixing |
| `mutexLcd` | Keeps the two ATMs from writing to the LCD at the same time |

## Usage

**ATM keys:**

| Key | Role |
|---|---|
| S1–S9, S10 | Digits 1–9, 0 |
| S11 | OK |
| S12 | Cancel |
| S13 / S14 / S15 | Select account A / B / C |
| S16 | Delete last digit |

**Session steps:**

1. Select the account (S13–S15).
2. Enter the PIN and press OK. The PINs are 1111 (A), 2222 (B) and 3333 (C).
3. Enter the maximum amount (between 10 lei and the account balance) and press OK.
4. The ATM makes random transfers (10–350 lei) from the selected account, 0.5–2 s apart. The LCD shows the remaining amount.
5. The session ends when the maximum amount is used up (`GATA`) or at the first refused transfer (`SOLD INSUF`).

**UART commands (terminal at 115200, 8N1):**

- `r` – generates a report (1000 ms of continuous CPU work), then prints the balances
- any other character – `COMANDA NECUNOSCUTA`

**The stress button** reduces the wait between transfers to 5–20 ms. Pressing it again turns stress mode off.

**Example UART messages** (the system output is in Romanian):

```text
BANCOMAT1: AC 120 LEI OK
BANCOMAT2: BA 80 LEI REFUZAT
AUDIT OK 3000 INTARZIERE 12MS
RAPORT: A=1000 B=500 C=1500
STRES ON
```

## Concurrency problems addressed

- **Race condition:** balances are read and changed only while holding the account's mutex. The audit locks all three accounts before adding them up.
- **Deadlock:** accounts are always locked in index order (A, B, C). Nothing is written to UART or the LCD while an account is locked.
- **Priority inversion:** FreeRTOS mutexes use priority inheritance, so the ATMs cannot keep the audit waiting while the Operator holds an account.

## Build and run

1. Open the project in **STM32CubeIDE** (tested with version 1.18.1).
2. **Project → Build All**, then **Run As → STM32 C/C++ Application**.
3. Open a serial terminal (PuTTY, Tera Term or the IDE console) on the ST-LINK port at 115200 baud.
4. Press the black reset button on the board to see the startup messages.
