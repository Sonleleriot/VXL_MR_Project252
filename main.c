#define F_CPU 8000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

// 1. C?U HÌNH VÀ TH? VI?N LCD 20X4
#define LCD_PORT PORTD
#define LCD_DDR  DDRD
#define RS PD0
#define EN PD1

void LCD_Command(unsigned char cmnd) {
	LCD_PORT = (LCD_PORT & 0x0F) | (cmnd & 0xF0);
	LCD_PORT &= ~(1<<RS);
	LCD_PORT |= (1<<EN);
	_delay_us(1);
	LCD_PORT &= ~(1<<EN);
	_delay_us(200);
	
	LCD_PORT = (LCD_PORT & 0x0F) | (cmnd << 4);
	LCD_PORT |= (1<<EN);
	_delay_us(1);
	LCD_PORT &= ~(1<<EN);
	_delay_ms(2);
}

void LCD_Char(unsigned char data) {
	LCD_PORT = (LCD_PORT & 0x0F) | (data & 0xF0);
	LCD_PORT |= (1<<RS);
	LCD_PORT |= (1<<EN);
	_delay_us(1);
	LCD_PORT &= ~(1<<EN);
	_delay_us(200);
	
	LCD_PORT = (LCD_PORT & 0x0F) | (data << 4);
	LCD_PORT |= (1<<EN);
	_delay_us(1);
	LCD_PORT &= ~(1<<EN);
	_delay_ms(2);
}

void LCD_Init() {
	LCD_DDR = 0xFF;
	_delay_ms(20);
	LCD_Command(0x02);
	LCD_Command(0x28);
	LCD_Command(0x0C);
	LCD_Command(0x06);
	LCD_Command(0x01);
	_delay_ms(2);
}

void LCD_String(const char *str) {
	while(*str) { LCD_Char(*str++); }
}

void LCD_Clear() {
	LCD_Command(0x01);
	_delay_ms(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
	uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};
	LCD_Command(0x80 | (col + row_offsets[row]));
}

// 2. TH? VI?N KEYPAD 4x5
char keys[4][5] = {
	{'7', '8', '9', 'D', 'C'}, // D = DEL, C = AC
	{'4', '5', '6', '*', '/'},
	{'1', '2', '3', '+', '-'},
	{'0', '.', 'M', 'A', '='}  // M = MODE, A = ANS
};

void Keypad_Init() {
	DDRA = 0x0F;
	PORTA = 0xFF;
	DDRB &= ~(1<<PB0);
	PORTB |= (1<<PB0);
}

char Keypad_Scan() {
	for (uint8_t r = 0; r < 4; r++) {
		PORTA = (PORTA | 0x0F) & ~(1 << r);
		_delay_us(10);
		
		if (!(PINA & (1 << PA4))) { _delay_ms(20); while(!(PINA & (1 << PA4))); return keys[r][0]; }
		if (!(PINA & (1 << PA5))) { _delay_ms(20); while(!(PINA & (1 << PA5))); return keys[r][1]; }
		if (!(PINA & (1 << PA6))) { _delay_ms(20); while(!(PINA & (1 << PA6))); return keys[r][2]; }
		if (!(PINA & (1 << PA7))) { _delay_ms(20); while(!(PINA & (1 << PA7))); return keys[r][3]; }
		if (!(PINB & (1 << PB0))) { _delay_ms(20); while(!(PINB & (1 << PB0))); return keys[r][4]; }
	}
	return 0;
}

// 3. THU?T TOÁN TÍNH TOÁN BI?U TH?C
const char* expr_ptr;
double parse_expression();

char peek() { return *expr_ptr; }
char get()  { return *expr_ptr++; }

double parse_factor() {
	if (peek() >= '0' && peek() <= '9') {
		return strtod(expr_ptr, (char**)&expr_ptr);
		} else if (peek() == '(') {
		get(); double result = parse_expression();
		if (peek() == ')') get();
		return result;
		} else if (peek() == '-') {
		get(); return -parse_factor();
		} else if (strncmp(expr_ptr, "sin(", 4) == 0) {
		expr_ptr += 4; double val = parse_expression();
		if (peek() == ')') get(); return sin(val * M_PI / 180.0);
		} else if (strncmp(expr_ptr, "cos(", 4) == 0) {
		expr_ptr += 4; double val = parse_expression();
		if (peek() == ')') get(); return cos(val * M_PI / 180.0);
		} else if (strncmp(expr_ptr, "tan(", 4) == 0) {
		expr_ptr += 4; double val = parse_expression();
		if (peek() == ')') get(); return tan(val * M_PI / 180.0);
		} else if (strncmp(expr_ptr, "sqrt(", 5) == 0) {
		expr_ptr += 5; double val = parse_expression();
		if (peek() == ')') get(); return sqrt(val);
		} else if (strncmp(expr_ptr, "log(", 4) == 0) {
		expr_ptr += 4; double val = parse_expression();
		if (peek() == ')') get(); return log10(val);
	}
	return 0;
}

double parse_term() {
	double result = parse_factor();
	while (peek() == '*' || peek() == '/' || peek() == '^') {
		if (peek() == '*') { get(); result *= parse_factor(); }
		else if (peek() == '/') { get(); result /= parse_factor(); }
		else if (peek() == '^') { get(); result = pow(result, parse_factor()); }
	}
	return result;
}

double parse_expression() {
	double result = parse_term();
	while (peek() == '+' || peek() == '-') {
		if (peek() == '+') { get(); result += parse_term(); }
		else if (peek() == '-') { get(); result -= parse_term(); }
	}
	return result;
}

double evaluate(const char* expr) {
	expr_ptr = expr;
	return parse_expression();
}

// 4. MÁY TR?NG THÁI VÀ CH??NG TRÌNH CHÍNH
typedef enum { STATE_NORMAL, STATE_MENU, STATE_M1, STATE_M2, STATE_M3 } CalcState;

int main(void) {
	LCD_Init();
	Keypad_Init();
	
	LCD_SetCursor(1, 3);
	LCD_String("Loadinggg....");
	_delay_ms(300);
	LCD_Clear();

	CalcState state = STATE_NORMAL;
	char buffer[50] = "";
	uint8_t b_idx = 0;
	double ans = 0.0;
	char display_str[16];
	
	uint8_t eq_step = 0;
	double a_val = 0, b_val = 0, c_val = 0;

	while (1) {
		char key = Keypad_Scan();
		
		if (key != 0) {
			if (state == STATE_NORMAL) {
				if (key == 'C') { // AC
					b_idx = 0; buffer[0] = '\0'; LCD_Clear();
				}
				else if (key == 'D') { // DEL
					if (b_idx > 0) {
						b_idx--;
						buffer[b_idx] = '\0';
						LCD_Clear();
						LCD_SetCursor(0,0);
						LCD_String(buffer);
					}
				}
				else if (key == 'M') { // MODE
					state = STATE_MENU;
					LCD_Clear();
					LCD_SetCursor(0,0); LCD_String("[CHON CHE DO]");
					LCD_SetCursor(1,0); LCD_String("1. N.Don, Mu, Can, Log");
					LCD_SetCursor(2,0); LCD_String("2. Sin, Cos, Tan");
					LCD_SetCursor(3,0); LCD_String("3. PT Bac 2");
				}
				else if (key == '=') {
					ans = evaluate(buffer);
					LCD_SetCursor(2, 0); LCD_String("=                  ");
					LCD_SetCursor(2, 2);
					dtostrf(ans, 8, 3, display_str);
					LCD_String(display_str);
					b_idx = 0; buffer[0] = '\0';
				}
				else if (key == 'A') { // ANS
					dtostrf(ans, 4, 2, display_str);
					strcat(buffer, display_str);
					b_idx = strlen(buffer);
					LCD_Clear(); LCD_String(buffer);
				}
				else {
					if (b_idx < 48) {
						buffer[b_idx++] = key; buffer[b_idx] = '\0';
						LCD_Clear(); LCD_SetCursor(0,0); LCD_String(buffer);
					}
				}
			}
			
			// TR?NG THÁI MENU F
			else if (state == STATE_MENU) {
				if (key == 'C') { // Thoát kh?i Mode Menu
					state = STATE_NORMAL; LCD_Clear(); LCD_String(buffer);
				}
				else if (key == '1') {
					state = STATE_M1; LCD_Clear();
					LCD_String("[MODE 1] Nhap phep:");
					LCD_SetCursor(1,0); LCD_String("1:( 2:) 3:^ 4:v 5:lg");
				}
				else if (key == '2') {
					state = STATE_M2; LCD_Clear();
					LCD_String("[MODE 2] Luong giac:");
					LCD_SetCursor(1,0); LCD_String("1:sin( 2:cos( 3:tan(");
				}
				else if (key == '3') {
					state = STATE_M3;
					eq_step = 0;
					b_idx = 0; buffer[0] = '\0';
					LCD_Clear();
					LCD_String("[PT B2: ax^2+bx+c=0]");
					LCD_SetCursor(1,0); LCD_String("Nhap a = ");
				}
			}
			
			// TR?NG THÁI MODE 1
			else if (state == STATE_M1) {
				if (key == '1') strcat(buffer, "(");
				else if (key == '2') strcat(buffer, ")");
				else if (key == '3') strcat(buffer, "^");
				else if (key == '4') strcat(buffer, "sqrt(");
				else if (key == '5') strcat(buffer, "log(");
				
				b_idx = strlen(buffer);
				state = STATE_NORMAL;
				LCD_Clear(); LCD_String(buffer);
			}
			
			// TR?NG THÁI MODE 2
			else if (state == STATE_M2) {
				if (key == '1') strcat(buffer, "sin(");
				else if (key == '2') strcat(buffer, "cos(");
				else if (key == '3') strcat(buffer, "tan(");
				
				b_idx = strlen(buffer);
				state = STATE_NORMAL;
				LCD_Clear(); LCD_String(buffer);
			}

			//  TR?NG THÁI MODE 3 (PT B?c 2)
			else if (state == STATE_M3) {
				if (key == 'C') {
					state = STATE_NORMAL; b_idx = 0; buffer[0]='\0'; LCD_Clear();
				}
				else if (key == 'D') {
					if (b_idx > 0) {
						b_idx--; buffer[b_idx] = '\0';
						LCD_SetCursor(eq_step + 1, 9);
						LCD_String(buffer); LCD_String(" ");
					}
				}
				else if (key == '=') {
					if (eq_step == 0) {
						a_val = atof(buffer);
						eq_step = 1;
						b_idx = 0; buffer[0] = '\0';
						LCD_SetCursor(2, 0); LCD_String("Nhap b = ");
					}
					else if (eq_step == 1) {
						b_val = atof(buffer);
						eq_step = 2;
						b_idx = 0; buffer[0] = '\0';
						LCD_SetCursor(3, 0); LCD_String("Nhap c = ");
					}
					else if (eq_step == 2) {
						c_val = atof(buffer);
						LCD_Clear();
						
						if (a_val == 0) {
							LCD_String("Loi: a phai khac 0!");
							} else {
							double delta = b_val * b_val - 4 * a_val * c_val;
							if (delta < 0) {
								LCD_String("Phuong trinh VN");
								} else if (delta == 0) {
								double x = -b_val / (2 * a_val);
								LCD_String("Nghiem kep:");
								LCD_SetCursor(1, 0); LCD_String("x = ");
								dtostrf(x, 6, 2, display_str); LCD_String(display_str);
								} else {
								double x1 = (-b_val + sqrt(delta)) / (2 * a_val);
								double x2 = (-b_val - sqrt(delta)) / (2 * a_val);
								LCD_String("Co 2 nghiem phan biet:");
								LCD_SetCursor(1, 0); LCD_String("x1 = ");
								dtostrf(x1, 6, 2, display_str); LCD_String(display_str);
								LCD_SetCursor(2, 0); LCD_String("x2 = ");
								dtostrf(x2, 6, 2, display_str); LCD_String(display_str);
							}
						}
						eq_step = 3;
					}
					else if (eq_step == 3) {
						state = STATE_NORMAL; b_idx = 0; buffer[0]='\0'; LCD_Clear();
					}
				}
				else {
					if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
						if (b_idx < 10) {
							buffer[b_idx++] = key; buffer[b_idx] = '\0';
							LCD_SetCursor(eq_step + 1, 9);
							LCD_String(buffer);
						}
					}
				}
			}
		}
	}
}