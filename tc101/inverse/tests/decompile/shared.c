/* opts: -mc -G -O */
/* Functions that share constants: TCC keeps equal ones of a file once, 1.25 and 1.25f too, so
   they do not lie in the file as in one compiled for the function alone. */
/* text uno: arg_4 * 1.25 + 7.5 */
/* text dos: arg_4 / 7.5 */
/* text tres: arg_4 * 1.25 - 3.0 */
/* text cuatro: arg_4 - 3.0 */
double uno(double a) { return a * 1.25 + 7.5; }
double dos(double a) { return a / 7.5; }
double tres(float a) { return a * 1.25f - 3.0; }
double cuatro(double a) { return a - 3.0; }
double cinco(double a) { return a > 3.0 ? a * 7.5 : a + 1.25; }
