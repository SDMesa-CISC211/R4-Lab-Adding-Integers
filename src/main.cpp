/*******************************************************************************
  Main Source File

  Company:
    Microchip Technology Inc.

  File Name:
    main.c

  Summary:
    This file contains the "main" function for a project. It is intended to
    be used as the starting point for CISC-211 Curiosity Nano Board
    programming projects. After initializing the hardware, it will
    go into a 0.5s loop that calls an assembly function specified in a separate
    .s file. It will print the iteration number and the result of the assembly 
    function call to the serial port.
    As an added bonus, it will toggle the LED on each iteration
    to provide feedback that the code is actually running.
  
    NOTE: PC serial port MUST be set to 115200 rate.

  Description:
    This file contains the "main" function for a project.  The
    "main" function calls the "SYS_Initialize" function to initialize the state
    machines of all modules in the system
 *******************************************************************************/


// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include <Arduino.h>

#define MAX_PRINT_LEN 2000

// Test cases for testing func that adds two numbers
static int32_t inp1Array[] = {  1, 24,  3, -100};
static int32_t inp2Array[] = {  7, 12, 39,    1};

static uint8_t uartTxBuffer[MAX_PRINT_LEN] = {0};
static char * pass = "PASS";
static char * fail = "FAIL";

extern "C"
{
    // VB COMMENT:
    // The ARM calling convention permits the use of up to 4 registers, r0-r3
    // to pass data into a function. Only one value can be returned to the 
    // C caller. The assembly language routine stores the return value
    // in r0. The C compiler will automatically use it as the function's return
    // value.
    //
    // Function signature
    extern int32_t asmFunc(int32_t, int32_t);
    // The nameStr variable is defined in the assembly code. Students will 
    // modify it in their assembly code, and we will check to see if it changed.
    extern uint32_t nameStrPtr;
    // These are defined by  the linker script. They are used to copy the 
    // initialized data from flash to RAM.
    extern "C" uint32_t __lab_data_load[], __lab_data_start[], __lab_data_end[];
}


// This constructor copies the initialized data from flash to RAM before main() is called.
__attribute__((constructor))
static void lab_data_init() 
{
    uint32_t *s = __lab_data_load, *d = __lab_data_start;
    while (d < __lab_data_end) *d++ = *s++;
}


void setup() 
{
  // put your setup code here, to run once:
  // Initialize the USB Serial connection
  Serial.begin(115200);
  
  // Wait up to 30 seconds for the Serial Monitor to be opened on your PC
  while (!Serial && millis() < 30000); 

  Serial.println("--- Arduino Uno R4 Assembly Serial Port Opened ---");

}


// Toggle the state of the built-in LED instantly
void toggleLED(void)
{
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}


// return failure count. A return value of 0 means everything passed.
static int testStringResult(int testNum, 
                      int32_t *passCount,
                      int32_t *failCount)
{
    // for this lab, each test case corresponds to a single pass or fail
    // But for future labs, one test case may have multiple pass/fail criteria
    // So I'm setting it up this way so it'll work for future labs, too --VB
    *failCount = 0;
    *passCount = 0;
    static char *s2 = "OOPS";
    
    /* Now check the string */
    int strTest = strcmp((char *)nameStrPtr, 
                         "Hello. My name is Inigo Montoya.");
    if (strTest == 0) // Make sure it changed! 0 means strs are equal
    {
        s2 = fail;  // assign the failure string to s1
        *failCount += 1;  // increment the failure count
    }
    else
    {
        s2 = pass;  // assign the pass string to s1
        *passCount += 1;  // increment the pass count
    }
           
    // build the string to be sent out over the serial lines
    snprintf((char*)uartTxBuffer, MAX_PRINT_LEN,
            "========= Test Number: %d\r\n"
            "modified name string: %s\r\n"
            "string test result:   %s\r\n"
            "\r\n",
            testNum,
            (char *)nameStrPtr,
            s2);

    printf((char *)uartTxBuffer);

    return *failCount;
    
}


// return failure count. A return value of 0 means everything passed.
static int testResult(int testNum, 
                      int32_t testInp1, 
                      int32_t testInp2, 
                      int32_t asmResult,
                      int32_t *passCount,
                      int32_t *failCount)
{
    // for this lab, each test case corresponds to a single pass or fail
    // But for future labs, one test case may have multiple pass/fail criteria
    // So I'm setting it up this way so it'll work for future labs, too --VB
    *failCount = 0;
    *passCount = 0;
    char *s1 = "OOPS";
    int32_t correctAnswer = testInp1 + testInp2;
    if (asmResult != correctAnswer)
    {
        s1 = fail;  // assign the failure string to s1
        *failCount += 1;  // increment the failure count
    }
    else
    {
        s1 = pass;  // assign the pass string to s1
        *passCount += 1;  // increment the pass count
    }
    
    // build the string to be sent out over the serial lines
    snprintf((char*)uartTxBuffer, MAX_PRINT_LEN,
            "========= Test Number: %d\r\n"
            "test input 1:    %8ld\r\n"
            "test input 2:    %8ld\r\n"
            "expected result: %8ld\r\n"
            "actual result:   %8ld\r\n"
            "pass/fail:       %s\r\n\r\n"
            "\r\n",
            testNum,
            testInp1,
            testInp2,
            correctAnswer,
            asmResult,
            s1);

#if USING_HW 
    // send the string over the serial bus using the UART
    DMAC_ChannelTransfer(DMAC_CHANNEL_0, uartTxBuffer, \
        (const void *)&(SERCOM5_REGS->USART_INT.SERCOM_DATA), \
        strlen((const char*)uartTxBuffer));
        // spin here until the UART has completed transmission
        // and the timer has expired
        //while  (false == isUSARTTxComplete ); 
        while (isUSARTTxComplete == false);
#endif

    return *failCount;
    
}



// *****************************************************************************
// *****************************************************************************
// Section: Main Entry Point
// *****************************************************************************
// *****************************************************************************
void loop ( void )
{
    
 

    // initialize all the variables
    int32_t inp1 = 0;
    int32_t inp2 = 0;
    int32_t result = 0;
    int32_t strPassCount = 0;
    int32_t strFailCount = 0;
    int32_t strMaxTestPoints = 10;  // This must match the points in the lab question rubric!
    uint32_t strTestPoints = 0;
    int32_t passCount = 0;
    int32_t failCount = 0;
    int32_t totalPassCount = 0;
    int32_t totalFailCount = 0;
    int32_t codeTestMaxPoints = 40;  // This must match the points in the lab question rubric!
    uint32_t numTestCases = sizeof(inp1Array)/sizeof(inp1Array[0]);

    // Loop forever
    bool strTestComplete = false;
    // Do the tests
    for (int testCase = 0; testCase < numTestCases; ++testCase)
    {
        // Toggle the LED to show we're running a new test case
        toggleLED();
        delay(100); // wait 100ms so we can see the LED toggle

        // set the input values
        inp1 = inp1Array[testCase];
        inp2 = inp2Array[testCase];

        // !!!! THIS IS WHERE YOUR ASSEMBLY LANGUAGE PROGRAM GETS CALLED!!!!
        // Call our assembly function defined in file asmFunc.s
        result = asmFunc(inp1, inp2);
        
        if (strTestComplete == false)
        {
            // check if the string was modified
            strTestComplete = true;
            failCount = testStringResult(testCase,
                                &strPassCount,&strFailCount);
            if (strPassCount == 1)
            {
                strTestPoints = strMaxTestPoints;
            }
            
        }
        
        // test the result and see if it passed
        failCount = testResult(testCase,inp1,inp2,result,
                                &passCount,&failCount);
        totalPassCount = totalPassCount + passCount;
        totalFailCount = totalFailCount + failCount;



    } // for each test case
    
    // When all test cases are complete, print the pass/fail statistics
    // Keep looping so that students can see code is still running.
    // We do this in case there are very few tests and they don't have the
    // terminal hooked up in time.
    uint32_t idleCount = 1;
    uint32_t totalTests = totalPassCount + totalFailCount;
    uint32_t codeTotalScore = codeTestMaxPoints*totalPassCount/totalTests;
    uint32_t totalScore = codeTotalScore + strTestPoints;
    
    bool firstTime = true;
    // Only send FINI the first time
    char *finiText = "FINI!!!!!\r\n";
    while(true)      // post-test forever loop
    {
        snprintf((char*)uartTxBuffer, MAX_PRINT_LEN,
                "========= %s: Post-test Idle Cycle Number: %ld\r\n"
                "Summary of tests: \r\n"
                "%ld of 1 string test(s) passed\r\n"
                "%ld points out of %ld points for string test\r\n"
                "%ld of %ld code tests passed\r\n"
                "Score: %ld points out of %ld points for code test\r\n"
                "Total score: %ld\r\n"
                "%s"
                "\r\n",
                (char *) nameStrPtr,idleCount,
                strPassCount,
                strTestPoints,strMaxTestPoints,
                totalPassCount, totalTests,
                codeTotalScore,codeTestMaxPoints,
                totalScore,
                finiText
                ); 
        printf((char*)uartTxBuffer);
        finiText = "";  // only send FINI the first time
        
    } // end - post-test forever loop
    
            
    /* Execution should not come here during normal operation */
}
/*******************************************************************************
 End of File
*/

