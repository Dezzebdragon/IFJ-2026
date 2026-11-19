import ifj26.*

@main
def main(): Unit =
  var a = 1
  if a < 0 then
    a = 0
  else if a == 0 then
    a = 1
  else
    a = 2
