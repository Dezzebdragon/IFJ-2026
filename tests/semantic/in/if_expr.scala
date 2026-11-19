import ifj26.*

@main
def main(): Unit =
  val a = 1
  val b = if a < 0 then 0 - a else a
  val c = if a < 0 then 1 else 2.5
  val d = if a < 0 then "neg" else "pos"
