import ifj26.*

def f(v: Int | String): Int =
  v match
    case n: Int =>
      n = 1
      n
    case _ => 0

@main
def main(): Unit =
  val ok = 0
