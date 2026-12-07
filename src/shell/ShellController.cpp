/*
MIT License

Copyright (c) 2022 Serkan KAYGIN

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include "ShellController.h"

#define F_P(x) (reinterpret_cast<const __FlashStringHelper *>(x))

// Error codes 1 to 6 are public (ShellCommon.h). The shell's own follow them.
// A handler return value of SHELL_ERR_UNKNOWN_ERROR or above is answered as SHELL_ERR_UNKNOWN_ERROR.
const int8_t SHELL_ERR_UNKNOWN_ERROR = 7;
const int8_t SHELL_ERR_BAD_COMMAND = 8;
const int8_t SHELL_ERR_COMMAND_TOO_LONG = 9;

const char PSTR_SHELL_ERR_BAD_ARGUMENT[] PROGMEM = "Bad or missing argument";
const char PSTR_SHELL_ERR_TIMEOUT[] PROGMEM = "Operation timed out";
const char PSTR_SHELL_ERR_ILLEGAL_STATE[] PROGMEM = "Illegal state";
const char PSTR_SHELL_ERR_IO[] PROGMEM = "I/O error";
const char PSTR_SHELL_ERR_COMMUNICATION[] PROGMEM = "Communication fault";
const char PSTR_SHELL_ERR_ILLEGAL_OPERATION[] PROGMEM = "Illegal operation";
const char PSTR_SHELL_ERR_UNKNOWN_ERROR[] PROGMEM = "Unknown error";
const char PSTR_SHELL_ERR_BAD_COMMAND[] PROGMEM = "Unknown command";
const char PSTR_SHELL_ERR_COMMAND_TOO_LONG[] PROGMEM = "Command too long";

// Text of error code N is entry N - 1
const char *const error_strings[] PROGMEM =
    {
        PSTR_SHELL_ERR_BAD_ARGUMENT,
        PSTR_SHELL_ERR_TIMEOUT,
        PSTR_SHELL_ERR_ILLEGAL_STATE,
        PSTR_SHELL_ERR_IO,
        PSTR_SHELL_ERR_COMMUNICATION,
        PSTR_SHELL_ERR_ILLEGAL_OPERATION,
        PSTR_SHELL_ERR_UNKNOWN_ERROR,
        PSTR_SHELL_ERR_BAD_COMMAND,
        PSTR_SHELL_ERR_COMMAND_TOO_LONG,
};

// ShellController inherits Print to optimize RAM space, has the following operation modes
const uint8_t PRINTMODE_IGNORE = 0;     // Ignores writes
const uint8_t PRINTMODE_REQUESTING = 1; // Forwarded to the request buffer
const uint8_t PRINTMODE_RESPONDING = 2; // Forwarded to requesting stream (CLI)
// Note: doing this using inner classes wasted 32 byte RAM

const char CR = 13;
const char LF = 10;

// largest value of the line counter request_len_ (8 or 16 bits wide)
#if SHELL_MAX_COMMAND_LEN < 255
#define REQUEST_LEN_STUCK 0xFF
#elif SHELL_MAX_COMMAND_LEN < 65535
#define REQUEST_LEN_STUCK 0xFFFF
#else
#error "SHELL_MAX_COMMAND_LEN must be below 65535"
#endif


//******************* ShellController Implementation ****************************

static ShellController *context_ = 0;

ShellController *ShellController::context()
{
  return context_;
}

void ShellController::begin(const ShellCommand commands[], const __FlashStringHelper *prompt)
{
  prompt_ = prompt;
  setCommands(commands);
}

void ShellController::setCommands(const ShellCommand commands[])
{
  commands_P_ = (PGM_P)commands;
}

void ShellController::setAdvancedCommands(const ShellCommand advanced_commands[])
{
  advanced_commands_P_ = (PGM_P)advanced_commands;
}

void ShellController::addEndpoint(Stream &stream)
{
  for (int8_t i = 0; i < SHELL_MAX_ENDPOINTS; i++)
  {
    Stream *s = endpoints_[i];
    if (s == &stream) // prevent duplicates
      break;
    if (!s) // find first empty cell and insert
    {
      endpoints_[i] = &stream;
      break;
    }
  }
}

void ShellController::removeEndpoint(Stream &stream)
{
  for (int8_t i = 0; i < SHELL_MAX_ENDPOINTS; i++)
  {
    Stream *s = endpoints_[i];
    if (s == &stream)
    {
      // found at index i, shift all to left and clear final cell
      for (int8_t j = i; j < SHELL_MAX_ENDPOINTS - 1; j++)
        endpoints_[j] = endpoints_[j + 1];
      endpoints_[SHELL_MAX_ENDPOINTS - 1] = 0;
      break;
    }
  }
}

Stream *ShellController::requestingEndpoint()
{
  return requesting_endpoint_;
}

size_t ShellController::write(uint8_t c)
{
  if (print_mode_ == PRINTMODE_REQUESTING)
  {
    if (!c) // NUL empties the line
    {
      request_len_ = 0;
    }
    else if (request_len_ == REQUEST_LEN_STUCK)
    {
      // too long to count: the line stays too long until CR or NUL
    }
    else if (c == SHELL_BACKSPACE_CHAR)
    {
      if (request_len_)
        request_len_--;
    }
    else
    {
      if (request_len_ < SHELL_MAX_COMMAND_LEN)
        request_buf_[request_len_] = c;
      request_len_++; // counts past the end of the buffer too, so that backspace works
    }
  }
  else if (print_mode_ == PRINTMODE_RESPONDING)
  {
    if (requesting_endpoint_)
      requesting_endpoint_->write(c);
  }
  return 1;
}

// assumes that bufptr point to the start char of command, spaces are converted to null, cmdptr points to the parameters
ShellCommand *ShellController::findCommandStruct_P_(PGM_P command_start_P, char *chptr)
{
  PGM_P cmd = command_start_P;
  while (cmd) // advanced commands can be null
  {
    PGM_P cmdp = (PGM_P)pgm_read_ptr_near(cmd);
    if (!cmdp) // check if final command
      break;
    if (strcasecmp_P(chptr, cmdp) == 0)
      return (ShellCommand *)cmd;
    cmd += sizeof(ShellCommand);
  }
  return 0;
}

int8_t ShellController::printHelp_(Print &out, PGM_P command_start_P, const char *cmd)
{
  // cmd == 0 means ALL, help for SPECIFIC command otherwise
  if (command_start_P) // advanced commands might not be set
    while (true)
    {
      PGM_P cmdp = (PGM_P)pgm_read_ptr_near(command_start_P);
      if (!cmdp)
        break;
      // traverses each command definition
      if (!cmd || strcasecmp_P(cmd, cmdp) == 0)
      {
        // enters here when command is found or help is for ALL commands
        if (!cmd) // ALL
        {
          // print command with spaces padded to the hend
          out.print(F_P(cmdp));
          int len = SHELL_HELP_NAME_WIDTH - strlen_P((PGM_P)cmdp);
          while (len-- > 0)
            out.write(' ');
          out.write(' ');
        }
        // Both ALL and SPECIFIC
        PGM_P hlptxtp = (PGM_P)pgm_read_ptr_near(command_start_P + sizeof(PGM_P) + sizeof(ShellCommandHandler));
        // write until dot (included)
        char c;
        do
        {
          c = pgm_read_byte_near(hlptxtp);
          if (c == 0)
            break;
          out.write(c);
          hlptxtp++;
        } while (c != '.');
        out.println();
        if (cmd) // SPECIFIC
        {
          out.print(F_P(cmdp));    // writes command (without spaces)
          out.print(F_P(hlptxtp)); // writes remaining chars after dot
          return SHELL_OK; // SPECIFIC returns after found
        }
      }
      command_start_P += sizeof(ShellCommand);
    }
  // ALL
  if (cmd)
    return SHELL_ERR_BAD_COMMAND; // answered with ERR_08:Unknown command
  out.println(F("\r\nFor more information on commands use HELP <cmd>."));
  return SHELL_OK;
}

int8_t ShellController::printHelp(Print &out, bool advanced, char *cmd)
{
  return printHelp_(out, advanced ? advanced_commands_P_ : commands_P_, cmd);
}

// `ERR-3` for a handler's own (negative) code, `ERR_01:Bad or missing argument` otherwise
void ShellController::printError_(Print &out, int8_t errorcode)
{
  if (errorcode < 0)
  {
    out.print(F("ERR"));
    out.print(errorcode);
    return;
  }
  out.print(F("ERR_0")); // all codes have one digit
  out.write('0' + errorcode);
  out.write(':');
  out.print(F_P(pgm_read_ptr_near(&(error_strings[errorcode - 1]))));
}

void ShellController::beginResponse_(Print *)
{
  context_ = this;
  print_mode_ = PRINTMODE_RESPONDING;
}

void ShellController::endResponse_(Print *out, int8_t error_code)
{
  if (error_code)
    printError_(*out, error_code);
  request_len_ = 0;
  out->println();
  if (prompt_)
    out->print(prompt_);
  if (requesting_endpoint_)
    requesting_endpoint_->flush(); // flush after command is executed, useful for buffered streams
  requesting_endpoint_ = 0;
  context_ = 0;
  print_mode_ = PRINTMODE_IGNORE;
}

ShellCommand *ShellController::findCommandDefinition(char *command)
{
  ShellCommand *cmddef = findCommandStruct_P_((PGM_P)commands_P_, command);
  if (!cmddef)
    cmddef = findCommandStruct_P_((PGM_P)advanced_commands_P_, command);
  return cmddef;
}

ShellCommandHandler ShellController::findCommandFunction(char *command)
{
  ShellCommand *cmddef = findCommandDefinition(command);
  return cmddef ? getFunctionByCommandStruct_P_(cmddef) : 0;
}

ShellCommandHandler ShellController::getFunctionByCommandStruct_P_(ShellCommand *cmd)
{
  return (ShellCommandHandler)((PGM_P)pgm_read_ptr_near(&(cmd->handler)));
}

int8_t ShellController::call(byte *command_line, Print &response)
{
  char *cmdstart;
  request_.begin(command_line);
  request_.readString(&cmdstart, true);
  // _request_buf_ptr points the first parameter (or null)
  ShellCommand *cmd = findCommandDefinition(cmdstart);
  if (!cmd)
    return SHELL_ERR_BAD_COMMAND;
  else
  {
    ShellCommandHandler func = getFunctionByCommandStruct_P_(cmd);
    int8_t ret = func(request_, response);
    // HELP passes on "unknown command" for the command it was asked about
    if (ret > SHELL_ERR_UNKNOWN_ERROR && ret != SHELL_ERR_BAD_COMMAND)
      ret = SHELL_ERR_UNKNOWN_ERROR;
    return ret;
  }
}

void ShellController::exec(byte *command_line, Print &out)
{
  beginResponse_(&out);
  int8_t errcode = call(command_line, out);
  endResponse_(&out, errcode);
}

void ShellController::exec(const __FlashStringHelper *command_line, Print &out)
{
  byte *start = &request_buf_[0];
  strncpy_P((char *)start, (PGM_P)command_line, SHELL_MAX_COMMAND_LEN);
  request_buf_[SHELL_MAX_COMMAND_LEN] = 0; // strncpy does not terminate a long string
  exec(start, out);
}

char *ShellController::pollLine(bool greedy)
{
  print_mode_ = PRINTMODE_REQUESTING;
  for (int8_t i = 0; i < SHELL_MAX_ENDPOINTS; i++)
  {
    Stream *s = endpoints_[i];
    if (!s) // optimize for single endpoint (as endpoints are aligned to left, no need to iterate further)
      break;
    while (s->available())
    {
      char c = s->read();
      if (c != CR)
      {
        if (c != LF) // LF ignored
          write(c & 0x7f);
      }
      else
      {
        requesting_endpoint_ = s;
        int8_t errcode = 0;
        if (request_len_ > SHELL_MAX_COMMAND_LEN)
        {
          errcode = SHELL_ERR_COMMAND_TOO_LONG;
        }
        else
        {
          request_buf_[request_len_] = '\0'; // null termination
          if (request_len_)
          { // empty command does not raise error
            print_mode_ = PRINTMODE_IGNORE;
            return (char *)request_buf_;
          }
        }
        beginResponse_(this);
        endResponse_(this, errcode);
        print_mode_ = PRINTMODE_REQUESTING; // go on collecting what follows the answered line
      }
      if (!greedy)
        break;
    }
  }
  print_mode_ = PRINTMODE_IGNORE;
  return 0;
}

void ShellController::tick(bool greedy)
{
  byte *cmdp = (byte *)pollLine(greedy); // sets _requesting_stream internally
  if (cmdp)
  {
    exec(cmdp, *this); //_response_out
  }
}

ShellController Shell; // create object
