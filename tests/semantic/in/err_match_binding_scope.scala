import ifj26.*

def f(v: Int | String): Int =
  val r = v match
    case n: Int => n
    case _ => 0
  n

@main
def main(): Unit =
  val ok = 0
