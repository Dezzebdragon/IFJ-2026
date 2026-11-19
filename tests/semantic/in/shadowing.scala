import ifj26.*

@main
def main(): Unit =
  val a = 1
  if a < 2 then
    val a = "inner"
    val b = a + "x"
  else
    val a = 2.5
