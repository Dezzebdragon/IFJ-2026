import ifj26.*

@main def main(): Unit =
  val b = 1 < 2
  val r = b match
    case true => "yes"
    case _ => "no"
  print(r)
  print("\n")
