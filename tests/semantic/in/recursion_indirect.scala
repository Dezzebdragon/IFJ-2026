import ifj26.*

def isEven(n: Int): Boolean =
  if n == 0 then
    return true
  else
    return isOdd(n - 1)

def isOdd(n: Int): Boolean =
  if n == 0 then
    return false
  else
    return isEven(n - 1)

@main
def main(): Unit =
  val r = isEven(4)
