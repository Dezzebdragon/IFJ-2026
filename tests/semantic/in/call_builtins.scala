import ifj26.*

@main
def main(): Unit =
  val a = readInt()
  val s = toStr(a)
  val n = strLength(s)
  val sub = subStr(s, 0, n)
  val o = ord(s, 0)
  val c = chr(o)
  val d = toInt(2.5)
  val m = readIntMaybe()
  print(s)
