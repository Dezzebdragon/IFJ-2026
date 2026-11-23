import ifj26.*

def f(v: Int): Int =
  v match
    case n: Int if n => 1
    case _ => 2

@main
def main(): Unit =
  val ok = 0
